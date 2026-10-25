/* Standard Driver Interface für AMD64 
 * */

#include <__stdarg_va_list.h>
#include <drivers/stddi/stddi.h>
#include <arch/amd64/kernel/std.h>
#include <arch/amd64/kernel/memman/map/mempage.h>
#include <arch/amd64/kernel/debug/serial.h>
#include <arch/amd64/kernel/memman/allocs/pgalloc.h>
#include <arch/amd64/kernel/memman/allocs/gtalloc.h>
#include <arch/amd64/kernel/memman/allocs/challoc.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

void _stddi_panic(const char *msg) {
    kpanic(msg);
}

bool _stddi_mempage_test(uintptr_t addr){
    return mempage_test_lock(addr);
}

size_t _stddi_mempage_get_lock_size(uintptr_t addr){
    return mempage_get_lock_size(addr) * PAGE_SIZE;
}

void _stddi_mempage_lock(uintptr_t start, size_t length){
    mempage_lock(start, length);
}

void _stddi_mempage_unlock(uintptr_t start){
    mempage_unlock(start);
}

void _stddi_debug(const char* msg, ...){
    va_list args;
    va_start(args, msg);
    vserial_printf(msg, args);
    va_end(args);
}

void* _stddi_pgalloc(size_t size){
    return pgalloc(size);
}

void _stddi_pgfree(void* mem){
    pgfree(mem);
}

void* _stddi_gtalloc(size_t size, uint16_t id){
    return gtalloc(size, id);
}

void _stddi_gtfree(void* mem, size_t size, uint16_t id){
    gtfree(mem, size, id);
}

void* _stddi_challoc(size_t size){
    return challoc(size);
}

void _stddi_chfree(void* mem, size_t size){
    chfree(mem, size);
}