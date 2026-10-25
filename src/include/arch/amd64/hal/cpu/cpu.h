/* CPU HAL INTERFACE */

#pragma once
#include <stdint.h>
#include <arch/amd64/kernel/std.h>

/* FEATURE FLAG DEFINITION 
 * BIT 0    :   X2APIC NUTZBAR*/

#define CPU_FEATURE_X2APIC (1ULL << 0)

/**
 * @brief Gibt die Virtuelle CPU ID aus
 * @return 32 Bit Virtuelle CPUID */
static inline uint32_t cpu_get_vcid(){
    uint32_t vcid;
    asm("movl %%gs:12, %0" : "=r"(vcid));
    return vcid;
}

/**
 * @brief Gibt die Physische CPU ID aus
 * @return 32 Bit Physische CPUID */
static inline uint32_t cpu_get_pcid(){
    uint32_t pcid;
    asm("movl %%gs:16, %0" : "=r"(pcid));
    return pcid;
}

/**
 * @brief Gibt die Feature Flags für den jeweiligen Kern aus
 * @note In kombination mit den CPU_FEATURE* Makros verwenden 
 * @return 64 Bit Feature Flags vom CPU */
static inline uint64_t cpu_get_feature_flags(){
    uint64_t ff;
    asm("movq %%gs:24, %0" : "=r"(ff));
    return ff;
}

/**
 * @brief Setzt die Feature Flags
 * @warning FLASCHE FLAGS FÜHREN ZUM CRASH!
 * @attention Der gesetzte Wert wird nicht gegengeprüft 
 * @param ff Die neuen Flags welche gesetzt werden sollen */
void _cpu_set_feature_flags(uint64_t ff);