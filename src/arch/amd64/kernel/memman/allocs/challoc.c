#include <arch/amd64/kernel/std.h>
#include <arch/amd64/kernel/memman/allocs/challoc.h>
#include <arch/amd64/kernel/smp/locks/spinlock.h>

/* Challoc Allokator 
 * Gestartet am 30.07.26 19:28 */

typedef uint64_t pool_ptr;

typedef struct ph {
    struct ph* next;
    uint64_t unused;
} __attribute__((packed)) pool_hole;

typedef struct {
    pool_hole* head;
    //pool_hole* tail;
    uintptr_t bump, bump_end;
    uint16_t size;
} pool_info;

// Platz für MAX 2KiB
static pool_info info[256];
static spinlock_t mtx;

bool _challoc_set_addr(uintptr_t addr){
    // Wenn das passiert gibt es noch viel größere Probleme als ein unfähiger CALLOC
    if (unlikely(addr == ADDR(VNULL))) return false;

    // Deswegen die festen 8MB
    int idx = 0;
    uint16_t sz = 16;
    for (uintptr_t npa = addr; npa < (addr + 8388608); npa+=32768){
        info[idx].bump = npa;
        info[idx].bump_end = npa+32768;
        info[idx].size = sz;
        sz += 16;
        idx++;
    }
    return true;
}

// Alloziert im Loch
static inline void* _challoc_hole(pool_info* pi){
    pool_hole* ph = pi->head;
    pi->head = ph->next;
    
    // TODO: Prüfen ob das wirklich nötig ist (scheinbar nicht)
    // if (unlikely(ph->next == NULL)) pi->tail = NULL;

    sunlock(&mtx);
    return (void*) ph;
}

// Alloziert über Bump
static inline void* _challoc_bump(pool_info* pi){
    if (unlikely(pi->bump > pi->bump_end - pi->size)){sunlock(&mtx); return NULL;}
    uintptr_t addr = pi->bump;
    pi->bump+=pi->size;
    sunlock(&mtx);
    return (void*) addr;
}

void* challoc(size_t size){
    if (unlikely(size == 0 || size > 2048)) return NULL;

    size_t asize = ALIGN_UP(size, 16);
    uint8_t idx = (asize >> 4) -1;

    slock(&mtx);

    if (likely(info[idx].head != NULL)) return _challoc_hole(&info[idx]);
    else return _challoc_bump(&info[idx]);
}

// Registriert ein neues Loch
static inline void _reg_hole(pool_info* pi, pool_hole* hole){
    hole->next = pi->head;
    pi->head = hole;
}

void chfree(void* mem, size_t size){
    if (unlikely(size == 0 || size > 2048)) return;

    size_t asize = ALIGN_UP(size, 16);
    uint8_t idx = (asize >> 4) -1;

    slock(&mtx);
    _reg_hole(&info[idx], (pool_hole*)mem);
    sunlock(&mtx);
}