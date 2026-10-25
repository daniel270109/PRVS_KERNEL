/* RANDOM API */

#include <stdint.h>
#include <stdbool.h>
#include <std/defs.h>
#include <arch/amd64/kernel/std.h>
#include <arch/amd64/hal/cpu/cpu.h>

// Speichert welche Kerne die RDSEED Api supporten
static bool rdseed_sup[MAX_CORES];

void rand_set_rdseed(uint32_t vcid, bool en){
    if (unlikely(vcid >= MAX_CORES)) kpanic("This is your fault. Its your fault that rand_set_rdseed failed!!");
    rdseed_sup[vcid] = en;
}

uint8_t getrandom8(){
    bool has_rdseed = rdseed_sup[cpu_get_vcid()];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        tsc &= 256;
        return (uint8_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[cpu_get_vcid()] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom8();
        }

        return (uint8_t) value;
    }
}

uint16_t getrandom16(){
    bool has_rdseed = rdseed_sup[cpu_get_vcid()];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        tsc &= 16384;
        return (uint16_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[cpu_get_vcid()] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom16();
        }

        return (uint16_t) value;
    }
}

uint32_t getrandom32(){
    bool has_rdseed = rdseed_sup[cpu_get_vcid()];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        tsc ^= 2;
        tsc &= UINT32_MAX;
        return (uint32_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[cpu_get_vcid()] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom32();
        }

        return (uint32_t) value;
    }
}

uint64_t getrandom64(){
    bool has_rdseed = rdseed_sup[cpu_get_vcid()];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        tsc ^= 2;
        return (uint64_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[cpu_get_vcid()] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom8();
        }

        return (uint64_t) value;
    }
}

uint8_t getrandom8f(uint32_t vcid){
    bool has_rdseed = rdseed_sup[vcid];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        tsc &= 256;
        return (uint8_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[vcid] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom8f(vcid);
        }

        return (uint8_t) value;
    }
}

uint16_t getrandom16f(uint32_t vcid){
    bool has_rdseed = rdseed_sup[vcid];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        return (uint16_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[vcid] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom16f(vcid);
        }

        return (uint16_t) value;
    }
}

uint32_t getrandom32f(uint32_t vcid){
    bool has_rdseed = rdseed_sup[vcid];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        return (uint32_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[vcid] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom32f(vcid);
        }

        return (uint32_t) value;
    }
}

attr(always_inline, no_stack_protector)
uint64_t getrandom64f(uint32_t vcid){
    bool has_rdseed = rdseed_sup[vcid];
    if (unlikely(!has_rdseed)){
        // Kein RDSEED Support
        // Mache ein paar Tricks mit RDTSC
        uint64_t tsc = rdtsc();
        return (uint64_t)tsc;
        // Es ist nicht komplett random, aber es bringt was
    } else {
        // Hier kann RDSEED verwendet werden
        uint64_t value;
        unsigned char ok;
        int saftey = 10000; // Statistisch gesehen unmöglich dass sowas passiert

        do {
            asm volatile(
                "rdseed %0\n\t"
                "setc %1"
                : "=r"(value), "=qm"(ok)
                :
                : "cc"
            );
        } while (!ok && (--saftey));

        if (unlikely(saftey == 0)){
            // Wenn der Code hier ankommt ist was mit rdseed falsch
            // Zur sicherheit sollte es deaktiviert werden
            rdseed_sup[vcid] = false;
            
            // Und dannach sollte die Funktion nochmal aufgerufen werden
            return getrandom64f(vcid);
        }

        return (uint64_t) value;
    }
}