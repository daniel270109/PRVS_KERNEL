/* REPRESENTATION EINES PCIe GERÄTES 
 * Für den kompletten Kernel gedacht
 * Selbes Prinzip wie bei "device.h"
 */

#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <kernel/device/device.h>

// PCIe Device Representation
struct pcidev {
    struct device dev;             // Standard Gerätedefinition
    uint16_t     vendor_id;        // Vendor ID
    uint16_t     device_id;        // Device ID
    uint8_t      revision_id;      // Revision ID
    uint8_t      prog_if;          // Programming Interface
    uint8_t      subclass;         // Subclass
    uint8_t      class_code;       // Class Code
    uint8_t      cache_line_size;  // Cache Line Size
    uint8_t      latency_timer;    // Latency Timer
    uint8_t      header_type;      // Header Type
    uint8_t      bist;             // Built-in Self Test
    uintptr_t    bar[6];           // Base Address Registers
    uint32_t     cardbus_cis_ptr;  // CardBus CIS Pointer
    uint16_t     subsystem_vendor_id; // Subsystem Vendor ID
    uint16_t     subsystem_id;     // Subsystem ID
    uint32_t     expansion_rom_base_addr; // Expansion ROM Base Address
    uintptr_t    capabilities_ptr; // Capabilities Pointer
    uint8_t      min_grant;        // Minimum Grant
    uint8_t      max_latency;      // Maximum Latency
};