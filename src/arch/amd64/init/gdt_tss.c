// Hauptsächlich nur für die GDT und TSS gedacht, weil die nur ein mal eingerichtet werden
// Keiner der Funktionen hier drinne besitzt einen Header
// Sie sind ausschlieslich über "extern" zu verwenden

#include <arch/amd64/kernel/memman/allocs/pgalloc.h>
#include <arch/amd64/kernel/std.h>
#include <stdint.h>

#define GDT_KERNEL_CODE 0x00AF9A000000FFFFULL // P=1, DPL=0, S=1, Type=Code, L=1
#define GDT_KERNEL_DATA 0x00CF92000000FFFFULL // P=1, DPL=0, S=1, Type=Data, W=1
#define GDT_USER_CODE   0x00AFFA000000FFFFULL // P=1, DPL=3, S=1, Type=Code, L=1
#define GDT_USER_DATA   0x00CFF2000000FFFFULL // P=1, DPL=3, S=1, Type=Data, W=1

// Stackgröße für die TSS Stacks
#define STACK_SIZE_TSS 16384

// GDT Descriptor
typedef struct {
    uint16_t size;
    uint64_t base;
} __attribute__((packed)) gdt_descriptor;

// TSS
typedef struct {
    uint32_t reserved1;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved2;
    uint64_t ist[7];
    uint64_t reserved3;
    uint16_t iopb;
} __attribute__((packed)) tss_t;

static gdt_descriptor gdtr_list[MAX_CORES];
static uint64_t gdt[MAX_CORES][32];
static uint8_t gdt_entry_count[MAX_CORES];
static tss_t tss_list[MAX_CORES] attr(aligned(32));

// Die CPU Local Array 
extern kcpu_lcl_t cpu_lcl_data[MAX_CORES];

// Erstellt die Kernel Descriptoren (64 Bit)
static inline void create_kernel_descriptors(uint64_t* base){
    // 1. Code Segment (da schon genullt nur sachen setzen die auf 1 stehen müssen)
    base[1] = GDT_KERNEL_CODE;

    // 2. Data Segment (selbes prinzip wie oben)
    base[2] = GDT_KERNEL_DATA;
}

// Erstellt Descriptor für den User Code
static inline void create_user_descriptors(uint64_t* base){
    // 1. Code Segment (da schon genullt nur sachen setzen die auf 1 stehen müssen)
    base[3] = GDT_USER_CODE;
    
    // 2. User Data
    base[4] = GDT_USER_DATA;
}

static inline void gdt_reload_segments(void) {
    asm volatile (
        // 1. Daten-Segmente laden (0x10 anpassen, falls abweichend)
        "mov $0x10, %%ax\n\t"
        "mov %%ax, %%ds\n\t"
        "mov %%ax, %%es\n\t"
        "mov %%ax, %%fs\n\t"
        "mov %%ax, %%gs\n\t"
        "mov %%ax, %%ss\n\t"

        // 2. Code-Segment per Far Return / Far Jump neu laden
        "pushq $0x08\n\t"            // Kernel CS Selektor
        "lea 1f(%%rip), %%rax\n\t"   // Ziel-Adresse laden
        "pushq %%rax\n\t"
        "lretq\n\t"                  // Long Return (Far Quad Return)
        "1:\n\t"
        : 
        : 
        : "rax", "memory"
    );
}

// Konfiguriert den GDTR neu und lädt ihn
static inline void repack_gdtr(uint64_t* base, uint32_t vcid){
    gdt_descriptor* desc = &gdtr_list[vcid];
    desc->base = (uint64_t)(uintptr_t)base;
    desc->size = (gdt_entry_count[vcid] * 8) -1;

    // Laden
    asm volatile("lgdt %0" : : "m"(*desc));

    gdt_reload_segments();
}

// Erstellt den TSS Descriptor
static inline void create_tss_descriptor(uintptr_t tss_addr, uint64_t* base){
    // Hier gibt es nicht viel zu kommentieren außer "Einträge erstellen"
    base[5] = (0x6DULL) |                         // Limit 0:15 (103)
             ((tss_addr & 0xFFFF) << 16) |       // Base 0:15
             ((tss_addr & 0xFF0000) << 16) |     // Base 16:23 (landet bei Bit 32)
             (0x89ULL << 40) |                   // Access: P=1, DPL=0, Type=9
             ((tss_addr & 0xFF000000ULL) << 32); // Base 24:31 (landet bei Bit 56)
    base[6] = (tss_addr >> 32);
}

// Lädt die GS Basis neu
static inline void reload_gs(uint32_t vcid){
    uint64_t data = (uint64_t) ADDR(&cpu_lcl_data[vcid]);
    uint32_t low = (uint32_t)((uintptr_t)data);
    uint32_t high = (uint32_t)(((uintptr_t)data) >> 32);
    asm volatile("wrmsr" :: "c"(0xC0000101), "a"(low), "d"(high));
}

/* ================================ */
/* ========== TSS SECTOR ========== */
/* ================================ */

uintptr_t create_tss(uint32_t cid){
    // 1. TSS holen
    tss_t* tss = &tss_list[cid];

    // 2. Stacks allokieren
    uint64_t rsp0 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(rsp0 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t rsp1 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(rsp1 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t rsp2 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(rsp2 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t ist1 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(ist1 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t ist2 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(ist2 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t ist3 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(ist3 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t ist4 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(ist4 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t ist5 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(ist5 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t ist6 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(ist6 == MEMPAGE_HHDM_BASE)) return 0;
    uint64_t ist7 = (uint64_t)(uintptr_t)P2V(pgalloc(STACK_SIZE_TSS)); if(unlikely(ist7 == MEMPAGE_HHDM_BASE)) return 0;

    // 3. Stacks in die TSS eintragen
    tss->rsp0 = rsp0 + STACK_SIZE_TSS; tss->rsp1 = rsp1 + STACK_SIZE_TSS; tss->rsp2 = rsp2  + STACK_SIZE_TSS;
    tss->ist[0] = ist1  + STACK_SIZE_TSS; tss->ist[1] = ist2  + STACK_SIZE_TSS; tss->ist[2] = ist3  + STACK_SIZE_TSS;
    tss->ist[3] = ist4  + STACK_SIZE_TSS; tss->ist[4] = ist5  + STACK_SIZE_TSS; tss->ist[5] = ist6  + STACK_SIZE_TSS;
    tss->ist[6] = ist7  + STACK_SIZE_TSS;
    
    return (uintptr_t) tss;
}

void tflush(uint16_t tss_selector) {
    asm volatile (
        "ltr %0"
        : 
        : "r"(tss_selector)
        : "memory"
    );
}

// ===================================

void gdt_tss_load(uint32_t vcid){
    // TSS erstellen
    uintptr_t tss_addr = create_tss(vcid);
    if (unlikely(tss_addr == 0)) kpanic("Error in process of creating TSS! Get this fixed");
    
    // GDT für diesen Kern abrufen
    uint64_t* base = gdt[vcid];

    // Descriptor anlegen (für User/Kernel)
    create_kernel_descriptors(base);
    create_user_descriptors(base);
    create_tss_descriptor(tss_addr, base);
    
    // Count auf 7 setzen
    gdt_entry_count[vcid] = 7;

    // Laden
    repack_gdtr(base, vcid);
    reload_gs(vcid);
    tflush(0x28);
}