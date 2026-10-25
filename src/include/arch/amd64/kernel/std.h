#pragma once
#include <std/stdlib.h>
#include <std/defs.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* --- Local Storage --- */
/**
 * GS Segment Struktur pro Kern
 * Enthält: 
 * - Thread Schedule Info
 * - Core ID
 * - Phys Core ID
 * - Canary */
typedef struct kcpu_lcl {
    /* Canary 
     * Bestenfalls nicht modifizieren nach einmaligen laden */
    uint64_t canary;

    /* Thread Info 
     * ACHTUNG: NICHT AUSERHALB DES SCHEDULERS VERWENDEN */
    uint16_t tid;
    uint16_t reserved;  // Falls später irgendwas wichtigeres kommt

    /* CPU INFO */
    uint32_t vcid;
    uint64_t pcid;
    uint64_t feature_flags;

    /* STACK INFO */
    uint64_t crsp;      // Der aktuelle Stack welcher verwendet wird (nicht IST!)

} attr(packed) kcpu_lcl_t;

/* --- INTERRUPTS --- */

// Deaktiviere Interrupts
#define cli() asm("cli")

// Aktiviere Interrupts
#define sti() asm("sti")

/* --- PAUSEN / HLT --- */

// Pausiere kurz 
#define pause() asm("pause")

// Pausiere bis zum nächsten Interrupt
#define hlt() asm("hlt")

// NOP Befehl
#define nop() asm("nop")

/* --- IO Befehle --- */

// Lese ein Byte von einem Port
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// Schreibe ein Byte an einen Port
static inline void outb(uint16_t port, uint8_t val) {
    asm("outb %0, %1" : : "a"(val), "Nd"(port));
}

// Lese ein Wort (2 Bytes) von einem Port
static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    asm("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// Schreibe ein Wort (2 Bytes) an einen Port
static inline void outw(uint16_t port, uint16_t val) {
    asm("outw %0, %1" : : "a"(val), "Nd"(port));
}

// Lese ein Doppelwort (4 Bytes) von einem Port
static inline uint32_t inl(uint16_t port) {
    uint32_t ret;
    asm("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// Schreibe ein Doppelwort (4 Bytes) an einen Port
static inline void outl(uint16_t port, uint32_t val) {
    asm("outl %0, %1" : : "a"(val), "Nd"(port));
}



/* --- WRMSR --- */

// Schreibe einen Wert in ein MSR (Model Specific Register)
static inline void wrmsr(uint32_t msr, uint64_t value) {
    uint32_t low = (uint32_t)(value & 0xFFFFFFFF);
    uint32_t high = (uint32_t)(value >> 32);
    asm("wrmsr" : : "c"(msr), "a"(low), "d"(high));
}

// Lese einen Wert aus einem MSR (Model Specific Register)
static inline uint64_t rdmsr(uint32_t msr) {
    uint32_t low, high;
    asm("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
    return ((uint64_t)high << 32) | low;
}

/* --- TSC --- */
static inline uint64_t rdtsc(){
    uint32_t low, high;
    asm("rdtsc" : "=a" (low), "=d" (high));
    return (((uint64_t)high << 32) | low);
}

/* --- CPUID --- */

/**
 * @brief Führt den CPUID-Befehl aus.
 * 
 * @param leaf Das Haupt-Feature (EAX)
 * @param subleaf Das Sub-Feature/Ebene (ECX, oft 0)
 * @param eax Output-Register EAX
 * @param ebx Output-Register EBX
 * @param ecx Output-Register ECX
 * @param edx Output-Register EDX
 */
static inline void cpuid(uint32_t leaf, uint32_t subleaf,
                         uint32_t *eax, uint32_t *ebx,
                         uint32_t *ecx, uint32_t *edx) {
    asm(
        "cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(leaf), "c"(subleaf)
    );
}

static inline void __attribute__((always_inline)) _x2apic_write(uint32_t reg, uint64_t val) {
    uint32_t low = (uint32_t)val;
    uint32_t high = (uint32_t)(val >> 32);
    asm volatile("wrmsr" : : "c"(reg), "a"(low), "d"(high) : "memory");
}

static inline uint64_t __attribute__((always_inline)) _x2apic_read(uint32_t reg) {
    uint32_t low, high;
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(reg));
    return ((uint64_t)high << 32) | low;
}

/** Kernel Panic */
void kpanic(const char* msg);

/* TRY CATCH */

/* Die sichere Rücksprungsadresse 
 * Soll nicht als Variable direkt verwendet werden */
extern uintptr_t ___idt_safe_ret[MAX_CORES];

/*
// Globales TRY
#define TRY(safe_return, vcid) {                  \
    do {                                    \
        ___idt_safe_ret[vcid] = safe_return;      \
    }                                       \
}

// Globales TRY Ende
#define TRY_END(vcid) ___idt_safe_ret[vcid] = 0;

Muss nochmal überarbeitet werden wegen eventuellen Problemen bei dem Thread Wechsel

*/