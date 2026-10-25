/* Spezieller Allokator NUR für Stacks
 * Basierend auf einen SMP Prinzip bei welchen jeder Kern 32 MB für Stacks alloziert via Page 
 * Gebaut um die unötigen Page prüfungen in SAFE-SPACE zu umgehen und Maximale Performance zu haben
 * 16.08.26 21:24 */

#include <std/stdlib.h>
#include <std/defs.h>
#include <std/buildcfg.h>
#include <stddef.h>
#include <stdint.h>
#include <arch/amd64/kernel/std.h>

#define SCHEDALLOC_SIZE 16384

#define SCHEDALLOC_BLOCK_SIZE 8192*8192

typedef struct {
    uint64_t start, end;
    uint64_t bump;
} __attribute__((aligned(8))) schedalloc_area;

typedef struct sh {
    struct sh* next;
} __attribute__((aligned(8))) schedalloc_hole;

static schedalloc_area areas[MAX_CORES] attr(aligned(32));
static schedalloc_hole* ch[MAX_CORES] attr(aligned(32));

void* schedalloc(uint32_t cid) {
    // 1. Aus der Freiliste nehmen (Lockless Per-Core)
    if (likely(ch[cid] != NULL)) {
        schedalloc_hole* hole = ch[cid];
        ch[cid] = hole->next;
        return (void*) hole;
    } 

    // 2. Bump Allocation aus dem Core-Area-Pool
    schedalloc_area* sa = &areas[cid];
    if (unlikely(sa->bump + SCHEDALLOC_SIZE > sa->end)) {
        return NULL; // Core Arena voll!
    }

    void* alloc_ptr = (void*) sa->bump;
    sa->bump += SCHEDALLOC_SIZE;
    
    return alloc_ptr;
}

void schedfree(void* stack, uint32_t cid) {
    if (unlikely(stack == NULL)) return;
    
    schedalloc_hole* hole = (schedalloc_hole*) stack;
    hole->next = ch[cid];
    ch[cid] = hole;
}

void _schedalloc_set(uint32_t cid, void* phys){
    if (phys == NULL) kpanic("The damn Stack Allocator got 0 as its base! There is very little possibility this is not a bug. Change the Kernel version, and if it happens again your system is crap");
    uintptr_t ps = P2V(phys);
    areas[cid].bump = ps;
    areas[cid].start = ps;
    areas[cid].end = ps + SCHEDALLOC_BLOCK_SIZE;
}