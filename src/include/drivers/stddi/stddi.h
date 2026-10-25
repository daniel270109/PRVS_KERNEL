/* Standard Driver Interface (STDDI)
 * Dient dazu ein Architekturunabhängiges Interface jeden Treiber zur verfügung zu stellen
 * Zum Bespiel kann der Treiber einfach _stddi_panic() aufrufen und es wird die 
 * Architekturspezifische Panic ausgelöst.
 
 * 04.10.26 11:51 */

#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/**
 * @brief Kernel Panic
 * @note  Löst die Architekturspezifische Kernel Panic aus
 * @param msg Die Kernel Panic Message */
void _stddi_panic(const char *msg);

// Einfacher Checksumme Check für 8 Bit Checksummen
static bool _stddi_checksum8_ok(const uint8_t* data, size_t len){
    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++) sum += data[i];
    return sum == 0;
}

// Einfacher Checksumme Check für 16 Bit Checksummen
static uint16_t _stddi_checksum16_ok(const uint8_t* data, size_t len){
    uint32_t sum = 0;
    for (size_t i = 0; i + 1 < len; i += 2){
        sum += ((uint16_t)data[i] << 8) | data[i + 1];
    }
    if (len & 1) sum += (uint16_t)data[len - 1] << 8;  // ungerade Länge
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)~sum;
}

// Prüft einen eintrag in der PBA Array auf LOCKED STATUS (also gesperrt)
bool _stddi_mempage_test(uintptr_t addr);

// Ruft die Lock Size eines gesperrten Bereiches ab in Byte
size_t _stddi_mempage_get_lock_size(uintptr_t addr);

// Sperrt einen RAM Bereich
void _stddi_mempage_lock(uintptr_t start, size_t length);

// Entsperrt einen RAM Bereich
void _stddi_mempage_unlock(uintptr_t start);

// Debug
void _stddi_debug(const char* msg, ...);

/**
 * @brief Alloziert via PAGE */
void* _stddi_pgalloc(size_t size);

/**
 * @brief Befreit ein via PAGE alloziertes Objekt
 * @warning NUR FÜR PAGE VERWENDEN */
void _stddi_pgfree(void* mem);

/**
 * @brief Alloziert via Global Tiny Slab
 * @param id Der GTALLOC bereich in welchen alloziert werden soll */
void* _stddi_gtalloc(size_t size, uint16_t id);

/**
 * @brief Befreit ein Gloabl Tiny Slab alloziertes Objekt
 * @warning NUR FÜR GTALLOC VERWENDEN
 * @param id Die ID des GTALLOC Bereiches wo das Objekt alloziert wurde */
void _stddi_gtfree(void* mem, size_t size, uint16_t id);

/**
 * @brief Alloziert via Cache ALLOC*/
void* _stddi_challoc(size_t size);

/**
 * @brief Beferit ein via CHALLOC alloziertes Objekt
 * @warning NUR FÜR CHALLOC VERWENDEN */
void _stddi_chfree(void* mem, size_t size);