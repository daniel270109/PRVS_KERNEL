#include <arch/amd64/kernel/memman/allocs/gtalloc.h>
#include <stdatomic.h>
#include <arch/amd64/kernel/std.h>
#include <stdint.h>

/* Page Allokator (Tiny)
 * Die Basis für kleine und blockbasierten Allokationen 
 * Ich habe (immernoch) keine Ahnung was ich hier überhaupt für ein Modell verwende, wichtig ist nur dass
 * es funktioniert und schnell ist.
 * 
 * Wird in festen 16 Byte blöcken verwaltet.
 * 
 * 03.05.2026 20:26 */

// Interne Struktur zum beschreiben von Löchern
typedef struct {
    uint64_t    address;
    void*       next_hole;
} __attribute__((packed)) pblock;

// Metadaten Struktur
typedef struct {
    uint64_t    bitmap;
    uint64_t    bump_addr;
    uint64_t    bump_end;
    pblock*     hole_stack[64];
    pblock*     new_hole_stack[64];
    volatile uint32_t lock;
    uint16_t    na_index;
} __attribute__((aligned(64))) pmetadata;

static pmetadata tmeta[4096]; // Metadaten (platz für 4096 Slab areas)
uint16_t tmeta_id_counter;

bool _gtalloc_set_start_addr(uint64_t addr, size_t size){
    if (unlikely(addr == ADDR(VNULL) || addr == ADDR(NULL))) return false;
    if (unlikely(tmeta_id_counter >= 4096)) return false;

    // Bump start/end setzen
    tmeta[tmeta_id_counter].bump_addr = addr;
    tmeta[tmeta_id_counter].bump_end = (uint64_t)(addr + size);
    tmeta_id_counter++;
    return true;
}

// Bit CEIL ersatz
static inline uint32_t bit_ceil_u32(uint32_t x)
{
    if (x <= 1)
        return 1;

    return 1U << (32 - __builtin_clz(x - 1));
}

/* @brief Registiert ein neues Loch 
 * 
 * @param size Die Größe des neuen Lochs
 * @param addr Die Startadresse des neuen Lochs
 * @param id Die ID des Bereichs
 * 
 * @attention Die Paramterer werden nicht auf unsinnige Werte geprüft.
 * Es kann also durch falsche Parameter ein Loch vorgespielt werden welches in NA Bereiche
 * oder über den verfügbaren RAM hinaus geht.*/
static inline void _talloc_register_hole(uint64_t addr, size_t size, uint16_t id){
    // 1. Zuerst muss das Loch in ein Slot eigeteilt werden
    uint32_t n_slots = (uint32_t) (size)/16;
    n_slots = bit_ceil_u32(n_slots);
    uint8_t slot = 63 - __builtin_clzll(n_slots);
    //int slot = (size >> 4) - 1;
    if (unlikely(slot >= 64)) slot = 63;

    pblock* new_hole = (pblock*) addr;
    new_hole->next_hole = tmeta[id].hole_stack[slot];
    tmeta[id].hole_stack[slot] = new_hole;
    /* Bei der Loch registrierung braucht man zwei Loch metadaten halter. 
     * Einer der das aktuelle Ende der Kette hält und den zweiten um den anfang der Kette zu halten.*/
}

/* @brief Führt eine Bump Operation aus 
 * 
 * @param size Größe die Allokiert werden soll 
 * @param id Die ID des Bereichs
 * 
 * @attention Wenn kein Platz mehr verfügbar ist, wird "0" zurückgegeben
 * 
 * @return Die Allokierte Adresse */
static inline uint64_t _talloc_bump(size_t size, uint16_t id){
    // 1. Temporären Wert errechnen
    uint64_t addr = tmeta[id].bump_addr + ALIGN_UP(size, 16);

    if (addr <= tmeta[id].bump_end){
        // Prüfung erfolgreich: Kann hier platziert werden
        uint64_t bump = tmeta[id].bump_addr;
        tmeta[id].bump_addr = addr;
        __atomic_clear(&tmeta[id].lock, __ATOMIC_RELEASE);
        return bump;
    } else {
        __atomic_clear(&tmeta[id].lock, __ATOMIC_RELEASE);
        return 0;
    }
}

/* @brief Allokiert in ein passenden Loch
 * @attention Wenn kein Loch in den Slot vorhanden ist wird "0" zurückgegeben
 * 
 * @param size Die zu allokierende Größe
 * @param slot Der Slot von dem Loch
 * @param id Die ID des Bereichs
 * 
 * @return Die Adresse für das allokierte Objekt */
static inline uint64_t _talloc_alloc_hole(size_t size, int slot, uint16_t id){

    // Prüfen ob in den Slot ein Loch vorhanden ist
    pblock* hole = tmeta[id].hole_stack[slot];
    
    tmeta[id].hole_stack[slot] = (pblock*)hole->next_hole;
    __atomic_clear(&tmeta[id].lock, __ATOMIC_RELEASE);
    return (uint64_t)hole;
}

void* gtalloc(size_t size, uint16_t id){
    if (unlikely(size == 0 || id >= tmeta_id_counter)) return NULL;
    // 1. Size auf 16 aufrunden
    uint32_t n_slots = (uint32_t) ALIGN_UP(size, 16) / 16;
    if (n_slots == 0) n_slots = 1;
    n_slots = bit_ceil_u32(n_slots);
    
    // Size ist jetzt garantiert eine Zweierpotenz-Vielfaches von 16 (z.B. 16, 32, 64, 128...)
    size = n_slots * 16; 

    while (__atomic_test_and_set(&tmeta[id].lock, __ATOMIC_ACQUIRE)) {
        __builtin_ia32_pause();
    }

    // 2. Loch Register prüfen
    int slot = 63 - __builtin_clzll(n_slots);
    
    if (likely(tmeta[id].hole_stack[slot] != NULL)) 
        return (void*) (uintptr_t) _talloc_alloc_hole(size, slot, id);
    else 
        return (void*) (uintptr_t) _talloc_bump(size, id);  
}

void gtfree(void* obj, size_t size, uint16_t id){
    // Einfach ein Neues Loch registrieren
    if (unlikely(size == 0 || id >= tmeta_id_counter)) return;
    uint32_t n_slots = (uint32_t) ALIGN_UP(size, 16) / 16;
    if (n_slots == 0) n_slots = 1;
    n_slots = bit_ceil_u32(n_slots);
    size = n_slots * 16; 

    while (__atomic_test_and_set(&tmeta[id].lock, __ATOMIC_ACQUIRE)) {
        __builtin_ia32_pause(); 
    }
    
    // Die korrigierte 'size' übergeben
    _talloc_register_hole((uint64_t)obj, size, id);
    
    __atomic_clear(&tmeta[id].lock, __ATOMIC_RELEASE);
}