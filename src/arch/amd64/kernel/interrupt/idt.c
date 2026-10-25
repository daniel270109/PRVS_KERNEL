/* IDT Interface */

// Dieses Interface sollte besonderst stabil sein für Ideale nutzung
// Für JEDEN Kern gibt es eine einzige IDT welche global gilt
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <arch/amd64/kernel/std.h>
#include <std/defs.h>
#include <std/stdlib.h>
#include <arch/amd64/kernel/interrupt/idt.h>
#include <arch/amd64/kernel/smp/locks/spinlock.h>

// END OF INTERRUPT (gegebenenfalls anpassen)
#define IRQ_EOI _x2apic_write(0x80B, 0ULL);

// GDT Segment für KERNEL (wird angepasst)
#define GDT_KSEG 0x08

// GDT Segment für USER (wird angepasst)
#define GDT_USEG 0x16

// IDT Eintrag 64 BIT
struct attr(packed) idte64 {
   uint16_t offset_1;        // offset bits 0..15
   uint16_t selector;        // a code segment selector in GDT or LDT
   uint8_t  ist;             // bits 0..2 holds Interrupt Stack Table offset, rest of bits zero.
   uint8_t  type_attributes; // gate type, dpl, and p fields
   uint16_t offset_2;        // offset bits 16..31
   uint32_t offset_3;        // offset bits 32..63
   uint32_t zero;            // reserved
};

// IDT Kontext Struktur
struct attr(packed) idtv_ctx {
    irqctx_handler_t handler;
    void* context;
};

// IDTR Struktur
struct attr(packed) idt_ptr{
    uint16_t limit;  // Größe der IDT minus 1 (in Bytes)
    uint64_t base;   // Die lineare 64-Bit Startadresse der IDT
};

typedef void (*irqctx_stub_t)(void);    


// Auf AMD64 gibt es nur 256 Vektoren pro Kern
// und unter diesen angewendeten Prinzip wären es
// 256 für den gesamten Kernel, was eigentlich reichen
// sollte für die meisten Geräte.

// Die globale IDT
static struct idte64 idt[256];

// Kontext Handler
struct idtv_ctx idt_ctx[256];

// IDTR
static struct idt_ptr idtr;

extern uintptr_t irqe_handler_table[32];
extern irqctx_stub_t irqctx_stubs[256];

/* +++ Allokator +++ 
 * Existiert einfach
 * Der wird schon noch irgendwann gebraucht werden */

#define IRQ_BITMAP_INDEX(vector)    ((vector) >> 6)
#define IRQ_BITMAP_BIT(vector)      ((vector) & 0x3F)
#define IRQ_VECTOR(index, bit)    (((index) << 6) | (bit))

static uint64_t irq_bmp[4];
static spinlock_t irqa_spin;

/* NOTIZ 
 * Vektor 0x48 reserviert für Thread System */

uint32_t irq_alloc(uint8_t min, uint8_t max){
    /* BIT 0-7  : VEKTOR
     * BIT 8-15 : VERGEBENE VEKTOREN
     * BIT 16   : ALLOC ERROR
     * BIT 17   : MAX GIVEN */
    if (unlikely(max == 255)) return (1 << 16);
    uint32_t ret = 0;
    
    // Max ist der startpunkt bei dem gesucht wird
    // Wenn es unter min geht wird abgebrochen mit einen Fehler

    int dec = max;
    int run = 0;

    slock(&irqa_spin);
    while(dec >= min){
        run = 0;
        for (uint8_t v = 255; v >= 33; v--){
            if (unlikely(!(irq_bmp[IRQ_BITMAP_INDEX(v)] & (1ULL << IRQ_BITMAP_BIT(v))))){
                run++;
                if (unlikely(run == dec)){
                    ret |= v;
                    ret |= (dec << 8);
                    if (unlikely(dec == max)) ret |= (1 << 17);
                    for (int i = 0; i < dec; i++) {
                        int vec = v + i;
                        irq_bmp[IRQ_BITMAP_INDEX(vec)] |= (1ULL << IRQ_BITMAP_BIT(vec));
                    }
                    sunlock(&irqa_spin);
                    return ret;
                }
            } else {
                run = 0;
            }
        }
        dec--;
    }

    ret |= (1 << 16);
    sunlock(&irqa_spin);
    return ret;
}

// Initialisiert den IRQ Allokator
static bool __irqa_init_fini = false;
static inline void irq_alloc_init(){
    if (unlikely(__irqa_init_fini)) return;
    // Erstes Loch: Von 33 bis 71 (38)
    // Zweites Loch: Von 73 bis 255 (182)

    irq_bmp[IRQ_BITMAP_INDEX(0x48)] |= (1ULL << IRQ_BITMAP_BIT(0x48));

    for (int i = 0; i < 32; i++){
        irq_bmp[IRQ_BITMAP_INDEX(i)] |= (1ULL << IRQ_BITMAP_BIT(i));
    }
    __irqa_init_fini = true; // Gegen erneutes aufrufen
}

void irq_free(uint32_t alloc){
    uint8_t count = IRQ_ALLOC_GET_N_VECTORS(alloc);
    uint8_t vector = IRQ_ALLOC_GET_VECTOR(alloc);

    // Fehlerhaften aufruf erkennen
    if (unlikely(count == 0 || vector < 33 || vector == 0x48)) return;
    if (unlikely((((uint16_t)vector + count) > 255))) return;
    for (uint8_t v = vector; v < (vector + count); v++){
        if (unlikely(v == 0x48)) return;
    }

    // Ab hier ist davon auszugehen dass es sich um unmodifizierte ALLOC Daten handelt
    slock(&irqa_spin);
    for (uint16_t i = 0; i < count; i++) {
        uint16_t v = vector + i;
        if (unlikely(v < 33 || v == 0x48 || v > 255)) kpanic("IDT FREE FAIL. Some dumb code called this function very wrong. Check source");
        irq_bmp[IRQ_BITMAP_INDEX(v)] &=
            ~(1ULL << IRQ_BITMAP_BIT(v));
    }
    sunlock(&irqa_spin);
}

/* --- Allokator Ende --- */


// Interner UGATE
static inline void _irq_reg_ugate(uint8_t vector, void* func, uint8_t ist, bool masked){
    // Auch hier wird davon ausgegangen dass alle Parameter gültig sind

    struct idte64* idte = &idt[vector];
    uintptr_t haddr = ADDR(func);

    idte->ist = ist & 0x7;
    idte->selector = GDT_USEG;

    uint8_t attr = (1 << 7) | (3 << 5) | 0xE;   // Default: Vektor ist direkt aktiv
    if (unlikely(masked)) attr &= ~(1 << 7);    // Vektor maskieren wenn gewünscht
    idte->type_attributes = attr;

    // Handler eintragen
    idte->offset_1 = haddr & 0xFFFF;
    idte->offset_2 = (haddr >> 16) & 0xFFFF;
    idte->offset_3 = (haddr >> 32) & 0xFFFFFFFF;

    idte->zero = 0; // Sicherheitshalber auch Zero erneut nullen
}

// Interner UGATE
static inline void _irq_reg_utrap(uint8_t vector, void* func, uint8_t ist, bool masked){
    // Auch hier wird davon ausgegangen dass alle Parameter gültig sind

    struct idte64* idte = &idt[vector];
    uintptr_t haddr = ADDR(func);

    idte->ist = ist & 0x7;
    idte->selector = GDT_USEG;

    uint8_t attr = (1 << 7) | (3 << 5) | 0xF;   // Default: Vektor ist direkt aktiv
    if (unlikely(masked)) attr &= ~(1 << 7);    // Vektor maskieren wenn gewünscht
    idte->type_attributes = attr;

    // Handler eintragen
    idte->offset_1 = haddr & 0xFFFF;
    idte->offset_2 = (haddr >> 16) & 0xFFFF;
    idte->offset_3 = (haddr >> 32) & 0xFFFFFFFF;

    idte->zero = 0; // Sicherheitshalber auch Zero erneut nullen
}

// Interner KGATE
static inline void _irq_reg_kgate(uint8_t vector, void* func, uint8_t ist, bool masked){
    // Auch hier wird davon ausgegangen dass alle Parameter gültig sind

    struct idte64* idte = &idt[vector];
    uintptr_t haddr = ADDR(func);

    idte->ist = ist & 0x7;
    idte->selector = GDT_KSEG;

    uint8_t attr = (1 << 7) | 0xE;              // Default: Vektor ist direkt aktiv
    if (unlikely(masked)) attr &= ~(1 << 7);    // Vektor maskieren wenn gewünscht
    idte->type_attributes = attr;

    // Handler eintragen
    idte->offset_1 = haddr & 0xFFFF;
    idte->offset_2 = (haddr >> 16) & 0xFFFF;
    idte->offset_3 = (haddr >> 32) & 0xFFFFFFFF;

    idte->zero = 0; // Sicherheitshalber auch Zero erneut nullen
}

// Interner KGATE
static inline void _irq_reg_ktrap(uint8_t vector, void* func, uint8_t ist, bool masked){
    // Auch hier wird davon ausgegangen dass alle Parameter gültig sind

    struct idte64* idte = &idt[vector];
    uintptr_t haddr = ADDR(func);

    idte->ist = ist & 0x7;
    idte->selector = GDT_KSEG;

    uint8_t attr = (1 << 7) | 0xF;              // Default: Vektor ist direkt aktiv
    if (unlikely(masked)) attr &= ~(1 << 7);    // Vektor maskieren wenn gewünscht
    idte->type_attributes = attr;

    // Handler eintragen
    idte->offset_1 = haddr & 0xFFFF;
    idte->offset_2 = (haddr >> 16) & 0xFFFF;
    idte->offset_3 = (haddr >> 32) & 0xFFFFFFFF;

    idte->zero = 0; // Sicherheitshalber auch Zero erneut nullen
}

void irq_register_kgate(uint8_t vector, void *func, bool masked){
    // Zuerst auf gültigkeit prüfen
    if (unlikely(vector < 32 || func == NULL)) return;

    // Ab hier in internen Bereich gehen
    _irq_reg_kgate(vector, func, 0, masked);
}

void irq_register_ktrap(uint8_t vector, void *func, bool masked){
    // Zuerst auf gültigkeit prüfen
    if (unlikely(vector < 32 || func == NULL)) return;

    // Ab hier in internen Bereich gehen
    _irq_reg_ktrap(vector, func, 0, masked);
}

// Interner IRQCTX KGATE
static inline void _irqctx_reg_kgate(uint8_t vector, irqctx_handler_t func, void* ctx, uint8_t ist, bool masked){
    // Es wird schon davon ausgegangen dass alle Parameter stimmen

    irqctx_stub_t handler = irqctx_stubs[vector];
    struct idtv_ctx* hctx = &idt_ctx[vector];

    // Befülle den Kontext zuerst
    hctx->context = ctx;
    hctx->handler = func;

    // Registrieren
    _irq_reg_kgate(vector, handler, ist, masked);
}

// Interner IRQCTX KTRAP
static inline void _irqctx_reg_ktrap(uint8_t vector, irqctx_handler_t func, void* ctx, uint8_t ist, bool masked){
    // Es wird schon davon ausgegangen dass alle Parameter stimmen

    irqctx_stub_t handler = irqctx_stubs[vector];
    struct idtv_ctx* hctx = &idt_ctx[vector];

    // Befülle den Kontext zuerst
    hctx->context = ctx;
    hctx->handler = func;

    // Registrieren
    _irq_reg_ktrap(vector, handler, ist, masked);
}

// Interner IRQCTX UGATE
static inline void _irqctx_reg_ugate(uint8_t vector, irqctx_handler_t func, void* ctx, uint8_t ist, bool masked){
    // Es wird schon davon ausgegangen dass alle Parameter stimmen

    irqctx_stub_t handler = irqctx_stubs[vector];
    struct idtv_ctx* hctx = &idt_ctx[vector];

    // Befülle den Kontext zuerst
    hctx->context = ctx;
    hctx->handler = func;

    // Registrieren
    _irq_reg_ugate(vector, handler, ist, masked);
}

// Interner IRQCTX UTRAP
static inline void _irqctx_reg_utrap(uint8_t vector, irqctx_handler_t func, void* ctx, uint8_t ist, bool masked){
    // Es wird schon davon ausgegangen dass alle Parameter stimmen

    irqctx_stub_t handler = irqctx_stubs[vector];
    struct idtv_ctx* hctx = &idt_ctx[vector];

    // Befülle den Kontext zuerst
    hctx->context = ctx;
    hctx->handler = func;

    // Registrieren
    _irq_reg_utrap(vector, handler, ist, masked);
}

void irqctx_register_kgate(uint8_t vector, irqctx_handler_t func, void *ctx, bool masked){
    if (unlikely(vector < 32)) return;  // Absicherung gegen ERROR HANDLER überschreibung
    if (unlikely(func == NULL)) return; // Absicherung gegen ungültigen Handler
    
    // Kontext kann NULL sein weil diese Funktion auch verwendet werden kann um
    // Standard Funktionen aufzurufen. Das ist zwar nicht wirklich optimal
    // aber erlaubt

    // (NOTE) Ab hier intern
    _irqctx_reg_kgate(vector, func, ctx, 0, masked);

}

void irqctx_register_ktrap(uint8_t vector, irqctx_handler_t func, void *ctx, bool masked){
    if (unlikely(vector < 32)) return;  // Absicherung gegen ERROR HANDLER überschreibung
    if (unlikely(func == NULL)) return; // Absicherung gegen ungültigen Handler
    
    // Kontext kann NULL sein weil diese Funktion auch verwendet werden kann um
    // Standard Funktionen aufzurufen. Das ist zwar nicht wirklich optimal
    // aber erlaubt

    // (NOTE) Ab hier intern
    _irqctx_reg_ktrap(vector, func, ctx, 0, masked);
}

void irqctx_register_ugate(uint8_t vector, irqctx_handler_t func, void *ctx, bool masked){
    if (unlikely(vector < 32)) return;  // Absicherung gegen ERROR HANDLER überschreibung
    if (unlikely(func == NULL)) return; // Absicherung gegen ungültigen Handler
    
    // Kontext kann NULL sein weil diese Funktion auch verwendet werden kann um
    // Standard Funktionen aufzurufen. Das ist zwar nicht wirklich optimal
    // aber erlaubt

    // (NOTE) Ab hier intern
    _irqctx_reg_ugate(vector, func, ctx, 0, masked);

}

void irqctx_register_utrap(uint8_t vector, irqctx_handler_t func, void *ctx, bool masked){
    if (unlikely(vector < 32)) return;  // Absicherung gegen ERROR HANDLER überschreibung
    if (unlikely(func == NULL)) return; // Absicherung gegen ungültigen Handler
    
    // Kontext kann NULL sein weil diese Funktion auch verwendet werden kann um
    // Standard Funktionen aufzurufen. Das ist zwar nicht wirklich optimal
    // aber erlaubt

    // (NOTE) Ab hier intern
    _irqctx_reg_utrap(vector, func, ctx, 0, masked);
}

void irq_mask(uint8_t vector){
    if (unlikely(vector < 32 || vector == 0x50)) return;

    struct idte64* idte = &idt[vector];
    idte->type_attributes &= ~(1 << 7);
}

void irq_unmask(uint8_t vector){
    if (unlikely(vector < 32 || vector == 0x50)) return;

    struct idte64* idte = &idt[vector];
    idte->type_attributes |= (1 << 7);
}

/**
 * @brief INIT funktion der IDT 
 * @warning Kein Teil des Headers, somit nur mit extern verwendbar*/
void idt_load(){
    // Wir unterscheiden zwischen den zwei stadien wo diese Funktion aufgerufen werden kann
    // 1: IDT noch nicht erstellt und nicht geladen
    // 2: IDT erstellt aber nicht geladen (besonders bei SMP)
    // Um zu erkennen wo wir uns befinden nehmen wir __irqa_init_fini
    // da der IRQ Allokator als letzes eingerichtet wird und somit das 
    // Ende eines erfolgreichen INIT IDT vorgangs bildet
    if (unlikely(!__irqa_init_fini)){
        // Stadium 1
        // Keine IDT vohanden

        // Wir fangen an die IDT zu erstellen
        // Zuerst sicherheitshalber ein memset auf die IDT ausführen
        memset(idt, 0, sizeof(idt));

        // Dann die Error Vektoren befüllen
        // Die Fault Vektoren verwenden IST 1 um bei einen eventuellen Stack Fehler kein
        // Tripple Fault zu produzieren
        for (uint8_t i = 0; i < 32; i++){
            if (unlikely(i == 8)){
                _irq_reg_ktrap(i, OBJ(irqe_handler_table[i], void), 2, false);
            } else if (unlikely(i == 1 || i == 3 || i == 4)){
                // TRAP Handler KERNEL
                _irq_reg_ktrap(i, OBJ(irqe_handler_table[i], void), 1, false);
            } else {
                // GATE Handler KERNEL
                _irq_reg_kgate(i, OBJ(irqe_handler_table[i], void), 1, false);
            }
        }

        // Ab hier sollte die IDT an sich bereit sein
        // Jetzt muss der Pointer erstellt werden
        idtr.base = (uint64_t) ADDR(idt);
        idtr.limit = (sizeof(idt)-1);

        // Ab hier kann sie geladen werden
        asm volatile("lidt %0" : : "m"(idtr));
        sti();

        // Und jetzt zuletzt den Allokator einrichten
        irq_alloc_init();
    
        // Durch den Allokator INIT wird auch verhinder das dieser Vorgang nochmal aufgerufen wird
        // da er __irq_init_fini auf true setzt
    } else {
        // Stadium 2
        // IDT vorhanden aber nicht geladen

        // Hierzu kann der Gloable IDTR verwendet werden
        asm volatile("lidt %0" : : "m"(idtr));
        sti();
        
        // Mehr ist es nicht
        // Das gute ist dieser Teil kann ohne spinlock durchlaufen, weil nichts
        // aktiv bearbeitet wird und somit die struktur vorhanden bleibt


    }
}