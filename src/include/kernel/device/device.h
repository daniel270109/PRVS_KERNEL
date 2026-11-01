/* STANDARD GERÄT DEFINITION 
 * Wird ein Gerät gefunden oder übergeben auf einer Architekturunabhängigen
 * Ebene braucht es eine Einheitliche Definition.
 * Diese Definition ist hier zu sehen.
 * Sie representiert immer jeweils EIN Gerät und kann beliebig erweitert 
 * werden in anderen Treibern falls benötigt über veerbung.
 * Die Grundetails eines Gerätes sind immer:
 * - (8 BIT)    Bustyp
 * - (64 BIT)   Busadresse (mit jeweiligen BUSTYPEFORMAT)
 * - (64 BIT)   Standard Ressourcen
 * - (32 BIT)   Geräteklasse (für drvman hauptsächlich aber frei verwendbar)
 * - (16x8BIT)  Gerätename (16 Bustaben)
 * ---> Gesamtlängt: 1+8+8+4+16 => 37 Byte (wenn packed)
 * Diese Struktur dient nur der ersten Representierung eines Gerätes! */

#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BUS_TYPE_PCIe = 0,
    BUS_TYPE_USB  = 1,
    BUS_TYPE_SATA = 2,
    BUS_TYPE_NVME = 3,
    BUS_TYPE_HDA  = 4
} bus_type_t;

struct device {
    bus_type_t  bus_type;          // Bustyp (PCIe, USB, ...)
    uint64_t    bus_addr;          // Busadresse (mit jeweiligen BUSTYPEFORMAT)
    uint64_t    std_res;           // Standard Ressourcen (z.b. PCIe BAR0)
    uint32_t    dev_class;         // Geräteklasse (für drvman hauptsächlich aber frei verwendbar)
    char        dev_name[16];      // Gerätename (16 Bustaben)
} __attribute__((packed));