/* C Interface zu diesen Stack Interface 
 * Hier stehen die etwas größeren bzw komplizierteren 
 * Funktionen des Stack Interfaces 
 *
 * Main Header ist "stack.h" in arch/amd64/kernel/sched/ 
 * Dort steht auch der Rest 
 * Dieser Code ist der letze der EARLY INIT Reihe */

#include <arch/amd64/kernel/sched/stack.h>
#include <arch/amd64/kernel/memman/allocs/pgalloc.h>
#include <arch/amd64/kernel/debug/serial.h>
#include <stdint.h>

#define STACK_SIZE 65536

// Ändert den Stack (Assembler, "stack_asm.asm") und springt zu _kinit
extern void _stck_switch(uint64_t new_stack);

// CPU Lokale Daten
extern kcpu_lcl_t cpu_lcl_data[MAX_CORES];

/** 
 * @brief Extern referenzierte INIT Funktion für den Stack 
 * @note Setzt den Stack und speichert ihn unter "Assigned" in der GS Base 
 * @param vcid Die Virtuelle Kern ID für welchen der Stack gesetzt werden soll
 * @warning Nur vor dem Thread INIT ausführen und NIEMALS DOPPELT AUSFÜHREN! SPRINGT AUF _KINIT*/
void _stack_init(uint32_t vcid){
    // Fange an den 16KiB Stack zu allozieren
    uintptr_t astack = ADDR(P2V(pgalloc(STACK_SIZE)));
    if (unlikely(astack == ADDR(VNULL) || vcid > MAX_CORES)) kpanic("Stack Allocation Failed");
    memset((void*)astack, 0, STACK_SIZE); // Stack mit 0 füllen (Sicherheitsmaßnahme)

    kcpu_lcl_t* lcl = &cpu_lcl_data[vcid];
    lcl->crsp = astack;

    _stck_switch(ALIGN_DOWN(astack + STACK_SIZE, 16));
    
    kpanic("Stack Switch failed! Serious Fault! Reboot!");
    unreachable();
}

