/* Fehler Handler für Vektoren 0 - 32 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <arch/amd64/kernel/std.h>
#include <std/defs.h>
#include <std/stdlib.h>
#include <arch/amd64/kernel/interrupt/idt.h>
#include <arch/amd64/kernel/smp/locks/spinlock.h>
#include <arch/amd64/hal/cpu/cpu.h>
#include <arch/amd64/kernel/debug/serial.h>

// Exception Stack
typedef struct {
    uint64_t rax, rbx, rcx, rdx, rsi, rdi, rbp, r8, r9, r10, r11, r12, r13, r14, r15; // Von uns gepusht
    uint64_t interrupt_num, error_code; // Vom Stub gepusht
    uint64_t rip, cs, rflags, rsp, ss;  // Von der CPU gepusht
} attr(packed) irqe_stack;

// Fehler Text Lookup
static char* namelookup[] = {
    "Fault - Divide Error occured!\n",
    "Fault/Trap - Debug Exception occured!\n",
    "Interrupt- NMI occured\n",
    "Trap - Breakpoint activated!\n",
    "Trap - Overflow occured!\n",
    "Fault - BOUND Range exceeded!\n",
    "Fault - Invalid Opcode detected!\n",
    "Fault - Device Not Available (Math)!\n",
    "ABORT - Double Fault occured (Critical) \n",
    "Fault - Coprocessor Overrun occured!\n",
    "Fault - Invalid TSS (this is not possible)\n",
    "Fault - Segment not Present!\n",
    "Fault - Stack Segment Fault occured!\n",
    "Fault - General Protection Fault occured!\n",
    "Fault - Page Fault occured!\n",
    "---Should not be used---",
    "Fault - x87 FPU Error (Math) occured!\n",
    "Fault - Alignment Check\n",
    "ABORT - Machine Check\n",
    "Fault - Floating Point Exception occured!\n",
    "Fault - Virtualization Exception occured!\n",
    "Fault - Control Proctection Excpetion occured!\n"
};

// TRY CATCH
uintptr_t ___idt_safe_ret[MAX_CORES];

// Spinlock
static spinlock_t irqe_spin;

attr(no_stack_protector, target("general-regs-only"))
void irqe_main(irqe_stack *stack){
    slock(&irqe_spin);
    const char* exc_name = "Unknown Exception / Interrupt";
    if (stack->interrupt_num < (sizeof(namelookup) / sizeof(namelookup[0]))) {
        exc_name = namelookup[stack->interrupt_num];
    }

    

    
    serial_printf("++++++++++++++++++++ CRITICAL ERROR ++++++++++++++++++++\n");
    serial_printf("ON CORE: %d (virt) AT ADDRESS %p\n", cpu_get_vcid(), stack->rip);
    serial_printf("TYPE: %sERROR CODE: %d\n", exc_name, stack->error_code);
    serial_printf("[REGISTERS]\nRAX: %p | RBX: %p | RCX: %p | RDX: %p\n", stack->rax, stack->rbx, stack->rcx, stack->rdx);
    serial_printf("RSI: %p | RDI: %p | RBP: %p | R8: %p\n", stack->rsi, stack->rdi, stack->rbp, stack->r8);
    serial_printf("R9: %p | R10: %p | R11: %p | R12: %p\n", stack->r9, stack->r10, stack->r11, stack->r12);
    serial_printf("R13: %p | R14: %p | R15: %p | CS: %p\n", stack->r13, stack->r14, stack->r15, stack->cs);
    serial_printf("RFLAGS: %p | RSP: %p | SS: %p\n", stack->rflags, stack->rsp, stack->ss);
    serial_printf("[SCHEDULE]\nThread: %d (NOT IMPLEMENTIED YET)\n", 0xFFFF);
    

    bool halt = true;   // Gibt an ob das System angehalten werden soll
    if (unlikely(___idt_safe_ret[cpu_get_vcid()] != 0ULL)){
        // Try Catch ist aktiv
        // Eventuell müsste hier noch der Stack gewechselt werden
        
        // Hier soll jetzt auf die sichere Rücksprungsadresse gesprungen werden
        // Das wird über den IRETQ Frame gemacht
        stack->rip = ___idt_safe_ret[cpu_get_vcid()];

        serial_printf("+++++ Catch triggered! Jumping to %p for SAFE RETURN +++++\n", stack->rip);
        ___idt_safe_ret[cpu_get_vcid()] = 0ULL; // Try zurücksetzen
        halt = false;   // System soll nicht angehalten werden
        return; // Zurück in den Asembler Handler
    } else serial_printf("++++++++++++ REBOOT YOUR PC VIA POWER BUTTON ++++++++++++\n");

    sunlock(&irqe_spin);
    while (halt) hlt();
    unreachable();
}

