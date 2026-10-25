#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <std/defs.h>

/* Tabellen Definitionen */

// RSDP 
typedef struct {
    uint64_t signature;      // Muss "RSD PTR " sein
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;       // 0 = v1.0, 2 = v2.0+
    uint32_t rsdt_address;  // Physische Adresse der RSDT (32-bit)
} __attribute__((packed)) rsdp_v1 ;

typedef struct {
    rsdp_v1 v1;
    uint32_t length;
    uint64_t xsdt_address;  // Physische Adresse der XSDT (64-bit)
    uint8_t extended_checksum;
    uint8_t reserved[3];
} __attribute__((packed)) rsdp_v2;

typedef struct {
    uint32_t signature; // Representiert die 4 Chars
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
} __attribute__((packed)) acpi_header;

// XSDT
typedef struct attr(packed) {
    acpi_header header;

    // Array mit den Addressen der Tabellen
    uint64_t    taddr[];
} xsdt;

// RSDT
typedef struct attr(packed) {
    acpi_header header;

    // Array mit den Addressen der Tabellen
    uint32_t    taddr[];
} rsdt;

typedef struct {
    uint32_t sig;
    uint32_t length;
} __attribute__((packed)) sa_header;

typedef struct {
    acpi_header header;
    uint32_t lapic_addr;
    uint32_t flags;
} __attribute__((packed)) madt_header;

typedef struct {
    uint8_t type;
    uint8_t length;
} __attribute__((packed)) madt_ics_header;

typedef struct {
    madt_ics_header header;
    uint8_t acpi_puid;
    uint8_t acpi_id;
    uint32_t flags;
} __attribute__((packed)) madt_ics_plapic;

typedef struct {
    madt_ics_header header;
    uint8_t ioapic_id;
    uint8_t reserved;
    uint32_t ioapic_addr;
    uint32_t gsi_base;
} __attribute__((packed)) madt_ics_ioapic;

typedef struct {
    madt_ics_header header;
    uint8_t bus;
    uint8_t source;
    uint32_t gsi;
    uint16_t flags;
} __attribute__((packed)) madt_ics_iso;

typedef struct {
    madt_ics_header header;
    uint16_t flags;
    uint32_t gsi;
} __attribute__((packed)) madt_ics_nmisource;

typedef struct {
    madt_ics_header header;
    uint8_t acpi_puid;
    uint16_t flags;
    uint8_t lapic_lint;
} __attribute__((packed)) madt_ics_lapicnmi;

typedef struct {
    madt_ics_header header;
    uint16_t reserved;
    uint64_t lapic_addr;
} __attribute__((packed)) madt_ics_lapicaddroverride;

typedef struct {
    uint32_t ioapic_addr;
    uint16_t flags;
    uint8_t mapped_irq;
    uint32_t gsi_base;
} __attribute__((aligned(16))) madt_ioapic_desc;

typedef struct {
    uint32_t ioapic_addr;
    uint16_t flags;
    uint32_t mapped_gsi;
    uint32_t gsi_base;
} __attribute__((aligned(16))) madt_ioapic_irq_desc;

/* ---- HPET ---- */
typedef struct __attribute__((packed)) {
    char signature[4];       // "HPET"
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
    
    // HPET-spezifische Felder
    uint32_t event_timer_block_id;
    
    // Das Base-Address-Register (Struktur für ACPI-Adressen)
    uint8_t address_space_id;    // 0 = MMIO, 1 = I/O Ports
    uint8_t register_bit_width;
    uint8_t register_bit_offset;
    uint8_t reserved1;
    uint64_t phys_address;
    
    uint8_t hpet_number;
    uint16_t minimum_tick;
    uint8_t page_protection;
} hpet_acpi_table_t;

typedef struct {
    uintptr_t addr;
    uint32_t period;
    uint16_t vendor_id;
    uint8_t revision;
    uint8_t comp_count;
    uint8_t hpet_number;
    bool is_64;
} hpet_desc;

typedef struct {
    uint64_t ecam_base;
    uint16_t n_seg;
    uint8_t  start_bus;
    uint8_t  end_bus;
    uint32_t reserved;
} __attribute__((packed)) mcfg_entry_t;

typedef struct {
    acpi_header header;
    uint64_t reserved;
    mcfg_entry_t list[];
} __attribute__((packed)) mcfg_t;