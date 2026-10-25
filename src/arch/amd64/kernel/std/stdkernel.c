/* STANDARD KERNEL FUNKTIONEN */
#include <arch/amd64/kernel/std.h>
#include <arch/amd64/kernel/device/hw_info.h>
#include <arch/amd64/kernel/debug/serial.h>
#include <stdint.h>

/* --- PANIC ---*/
attr(noreturn, no_stack_protector, noinline)
void kpanic(const char* msg){
    /* SERIAL OUTPUT */
    serial_write(msg);
    
    /* HLT SCHLEIFE */
    cli();
    while(1) hlt();
    unreachable();
}

attr(noreturn, no_stack_protector)
void __stack_chk_fail(void){
    kpanic("[CRITICAL ERROR] Stack Check Failed. There are alot of Reasons why this could happen. Check you Kernel Version.");
    unreachable();
}
