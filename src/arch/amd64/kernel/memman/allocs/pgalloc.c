/* Page Allokator 
 * 
 * Der Page allokator hat die Aufgabe einzelne Seiten (4kB Blöcke) zu verwalten und vergeben.
 * Er bildet die unterste ebene der Speicherverwaltung (siehe notizen.txt) und muss konstant 
 * pro allokation auf die PAGE BLOCKED ARRAY (PBA) Bereiche prüfen. Gemacht wird das ebenfalls
 * in 4kB Page Blöcken (1 Bit = 1 Page).
 * Dieser Allokator soll weitestgehend architekturunabhängig laufen, darf aber einzelne spezielle
 * architekturabhängige befehle verwenden WENN es für diesen befehl auf anderen Architekturen 
 * einen 1 zu 1 ersatz gibt.
 *
 * +++ Dieser Allokator muss kein Free besitzen +++ 
 * 
 * 09.08.26 12:24 */

#include <arch/amd64/kernel/memman/allocs/pgalloc.h> 
#include <std/buildcfg.h>                   // Für die PAGE_SIZE
#include <std/stdlib.h>                     // Für die Built-Ins
#include <std/defs.h>
#include <arch/amd64/kernel/device/hw_info.h>
#include <stddef.h>
#include <stdint.h>
#include <arch/amd64/kernel/smp/locks/spinlock.h>
#include <arch/amd64/kernel/memman/map/mempage.h>
#include <arch/amd64/kernel/std.h>

#define PALLOC_CHECKSUM 0x8e32d4aa5432eff5

// Für Löcher
typedef struct p_hole{
    uint64_t checksum;
    struct p_hole* next;
} attr(aligned(64)) palloc_hole;

static uintptr_t bump;
static spinlock_t palloc_gspin;
static palloc_hole* hole_stack[64];


static inline void* alloc_hole(uint8_t slot, uint64_t n){
    palloc_hole* hole = hole_stack[slot];
    hole_stack[slot] = hole->next;

    uint64_t hole_pages = 1ULL << slot;
    uint64_t remaining = hole_pages - n;
    uintptr_t hole_phys = V2P(hole);

    hw_info.page_array[PHYS_TO_PAGE(hole_phys)] = (n << 1ULL);
    uintptr_t rest_addr = (uintptr_t)hole + (n * PAGE_SIZE);

    while (remaining != 0) {
        uint8_t rslot;

        if (remaining == 1) rslot = 0;
        else rslot = 63 - __builtin_clzll(remaining);

        uint64_t rest_pages = 1ULL << rslot;
        palloc_hole* new_hole = OBJ(rest_addr, palloc_hole);

        new_hole->checksum = PALLOC_CHECKSUM;
        new_hole->next = hole_stack[rslot];
        hole_stack[rslot] = new_hole;

        rest_addr += rest_pages * PAGE_SIZE;
        remaining -= rest_pages;
    }

    sunlock(&palloc_gspin);
    return (void*)hole_phys;
}

// Registriert ein Loch
static inline void pgalloc_reg(uintptr_t addr, uint64_t n_pages){
    while (n_pages != 0) {
        uint8_t slot;
        if (n_pages == 1) {
            slot = 0;
        } else {
            slot = 63 - __builtin_clzll(n_pages);
        }
        uint64_t hole_pages = 1ULL << slot;
        palloc_hole* new_hole = OBJ(P2V(addr), palloc_hole);

        new_hole->checksum = PALLOC_CHECKSUM;
        new_hole->next = hole_stack[slot];
        hole_stack[slot] = new_hole;

        addr += hole_pages * PAGE_SIZE;
        n_pages -= hole_pages;
    }
}

void* pgalloc_pages(uint64_t n){
    if (unlikely(n == 0)) return NULL;
    slock(&palloc_gspin);
    uint8_t tempslot = (n <= 1) ? 0 : ((64 - __builtin_clzll(n - 1)));
    if (unlikely(tempslot >= 64)) tempslot = 63;
    if (likely(hole_stack[tempslot] != NULL)) return alloc_hole(tempslot, n);
    if (likely(tempslot < 63 && hole_stack[tempslot+1] != NULL)) return alloc_hole((tempslot + 1), n);
    if (likely(tempslot < 62 && hole_stack[tempslot+2] != NULL)) return alloc_hole((tempslot+2), n);

    // Wenn hier dann wird über BUMP gearbeitet
    
    /* Durch die Page Array ist hier ein guter schutz geboten */
    uint64_t* page_array = hw_info.page_array;
    //uint64_t real_pages = (tempslot == 0) ? 1 : (1ULL << tempslot);

    uintptr_t bump_temp = bump; // Starte bei BUMP
    uint64_t n_found = 0;       // Gefundene (Freie) Pages
    while (bump_temp < hw_info.hhdm_size) {
        // Und scanne hier die Page array nach möglichen Sperrzonen ab
        // bump_temp wird hier immer wieder erhöht
        uint64_t page_entry = page_array[PHYS_TO_PAGE(bump_temp)];
        if (unlikely(page_entry & 1)) {
            // Loch registrieren
            if (likely(n_found > 0ULL)){
                pgalloc_reg(bump, n_found);
            }

            // Skippen
            uint64_t skip_pages = ((uint64_t) (page_entry >> 1));
            if (unlikely(skip_pages == 0)) skip_pages = 1; // Das hier springt automatisch eine Page vor (next Jump als fallback)
            bump_temp += (skip_pages * PAGE_SIZE);
            bump = bump_temp;
            n_found = 0;
            continue;
        }
        n_found++;
        if (unlikely(n_found == n)){
            uintptr_t b = bump;
            bump = bump_temp + PAGE_SIZE;
            page_array[PHYS_TO_PAGE(b)] |= (n << 1);
            sunlock(&palloc_gspin);
            return (void*) b;
        }
        bump_temp+= PAGE_SIZE;
    }

    // Kein speicher mehr
    if (n_found > 0) {
        pgalloc_reg(bump, n_found);
    }
    sunlock(&palloc_gspin);
    kpanic("Ouch! Page allocator out of memory! Might consider upgrading your system or using a different kernel.");
    return NULL;
}

void* pgalloc(size_t size){
    // Diese Funktion ist wirklich nur ein Wrapper für pgalloc_pages um Bytes zu Pages umzuwandeln
    // Die wirkliche Logik sitzt in pgalloc_pages
    if (unlikely(size == 0 || size > (SIZE_MAX - PAGE_SIZE))) return NULL;
    size = ALIGN_UP(size, PAGE_SIZE);
    uint64_t n_pages = size / PAGE_SIZE;
    return pgalloc_pages(n_pages);
}

void pgfree(void* mem){
    if(unlikely(mem == NULL)) return;
    slock(&palloc_gspin);
    uint64_t entry = hw_info.page_array[PHYS_TO_PAGE(mem)];
    uint64_t n_slots = ((uint64_t)(entry >> 1));
    if (unlikely(entry == 0)) kpanic("Something gone terribly wrong here in pgalloc");
    if (unlikely(mempage_test_lock((uintptr_t)mem))) {sunlock(&palloc_gspin); return;}

    // Loch registrieren (FIFO)
    pgalloc_reg(ADDR(mem), n_slots);
    hw_info.page_array[PHYS_TO_PAGE(mem)] = 0;
    sunlock(&palloc_gspin);
}

void _pgalloc_set_bump_start(uintptr_t bump_start){
    bump = ALIGN_UP(bump_start, PAGE_SIZE);
}