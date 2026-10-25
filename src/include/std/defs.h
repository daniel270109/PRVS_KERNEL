#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "buildcfg.h"
/* Definitionen für NON Builtins (sowie __asm__) */

#pragma once

/* Assembler Zugriff Platformunabhängig */
#define asm(...) __asm__ volatile(__VA_ARGS__)

/* Attribute */
#define attr(...) __attribute__((__VA_ARGS__))

/* Ausrichten nach oben */
#define ALIGN_UP(addr, align) (((addr) + (align) - 1) & ~((align) -1))

/* Ausrichten nach unten*/
#define ALIGN_DOWN(addr, align) (((addr)) & ~((align) -1))

/* NULL */
#define NULL ((void*)0)

/* Speicher & Mapping */

// 1. Physische Adresse -> Page-Index
#define PHYS_TO_PAGE(addr) ((uint64_t)(addr) >> PAGE_SHIFT)

// 2. Page-Index -> Physische Startadresse der Page
#define PAGE_TO_PHYS(page) ((uint64_t)(page) << PAGE_SHIFT)

/* Mapping (befindet sich hier weil so häufig verwendet)*/
/**
 * @brief Die Basis zu dem MMIO Fenster auf AARCH64 und AMD64
 * @note Kann beliebig verändert werden, die mempage passt sich an */
#define MEMPAGE_MMIO_BASE 0xFFFFFF8000000000ULL

/**
 * @brief Die Basis zu der Higher Half Direct Map (HHDM) auf AARCH64 und AMD64
 * @note Kann beliebig verändert werden, die mempage passt sich an */
#define MEMPAGE_HHDM_BASE 0xFFFF800000000000ULL

// Rechnet von Virtuell (HHDM) zu Physisch um
#define V2P(addr) ((uintptr_t)(addr) - (uintptr_t)MEMPAGE_HHDM_BASE)

// Rechnet von Physisch zu Virtuell um
#define P2V(addr) ((uintptr_t)(addr) + (uintptr_t)MEMPAGE_HHDM_BASE)

// Rechnet von Physisch zu MMIO um
#define P2M(addr) ((uintptr_t)(addr) + (uintptr_t)MEMPAGE_MMIO_BASE)

// Rechnet von Virtuell (HHDM) zu MMIO um
#define V2M(addr) (V2P(addr) + (uintptr_t)MEMPAGE_MMIO_BASE)

// Rechnet von Virtuell (MMIO) zu Physisch um
#define M2P(addr) ((uintptr_t)(addr) - (uintptr_t)MEMPAGE_MMIO_BASE)

// Wandelt Objekt Zu Adresse um
#define ADDR(obj) ((uintptr_t)obj)

// Wandelt Adresse zu Objekt um
#define OBJ(addr, type) ((type*)(addr))

// Virtuelles NULL
#define VNULL (void*)MEMPAGE_HHDM_BASE

// MMIO NULL
#define MNULL (void*)MEMPAGE_MMIO_BASE

/* Memory Reads / Writes */
static inline void  __attribute__((unused)) mwrite8(
    uintptr_t address,
    uint8_t value)
{
    *(volatile uint8_t*) address = value;
}

static inline void  __attribute__((unused)) mwrite16(
    uintptr_t address,
    uint16_t value)
{
    *(volatile uint16_t*) address = value;
}

static inline void  __attribute__((unused)) mwrite32(
    uintptr_t address,
    uint32_t value)
{
    *(volatile uint32_t*) address = value;
}

static inline void  __attribute__((unused)) mwrite64(
    uintptr_t address,
    uint64_t value)
{
    *(volatile uintptr_t*) address = value;
}

static inline uint8_t  __attribute__((unused)) mread8(
    uintptr_t address)
{
    return *(volatile uint8_t*) address;
}

static inline uint16_t  __attribute__((unused)) mread16(
    uintptr_t address)
{
    return *(volatile uint16_t*) address;
}

static inline uint32_t  __attribute__((unused)) mread32(
    uintptr_t address)
{
    return *(volatile uint32_t*) address;
}

static inline uint64_t  __attribute__((unused)) mread64(
    uintptr_t address)
{
    return *(volatile uint64_t*) address;
}

/* Assembler Shortcuts sind den jeweiligen ARCHs vorbehalten und gehören in den ARCH Ordner */
