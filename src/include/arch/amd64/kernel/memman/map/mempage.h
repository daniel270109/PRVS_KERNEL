/* Hier befindet sich der Architekturunabhängige Paging Code 
 * Muss auf AMD64 und aarch64 mit GLEICHEN Ergebniss laufen 
 * 
 * Header erstellt 06.08.26 15:05 */

#include <std/defs.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MEMPAGE_P        (1ULL << 0)
#define MEMPAGE_RW       (1ULL << 1)
#define MEMPAGE_US       (1ULL << 2)
#define MEMPAGE_PS       (1ULL << 7)
#define MEMPAGE_NX       (1ULL << 63)

/** 
 * @brief Fügt eine Sperrone zu dem Kernel hinzu
 * @note Untere und obere Grenze werden auf PAGE_SIZE ausgerichtet 
 * @param start Der Anfang des zu sperrenden Bereiches 
 * @param length Die größe des zu sperrenden Bereiches in Byte */
void mempage_lock(uintptr_t start, size_t length);

/** 
 * @brief Entfernt eine Sperrone von dem Kernel
 * @note Adresse wird auf PAGE_SIZE ausgerichtet 
 * @param start Der Anfang des zu sperrenden Bereiches 
 * @attention Die Funktion wird den Page eintrag löschen */
void mempage_unlock(uintptr_t start);


/** 
 * @brief Prüft ob eine Adresse gesperrt ist
 * @param addr Die Adresse welche geprüft werden soll
 * @note Wird intern auf PAGE_SIZE nach unten ausgerichtet
 * @return true wenn GESPERRT | false wenn FREI */
bool mempage_test_lock(uintptr_t addr);

/** 
 * @brief Gibt an wie viele Pages gesperrt sind bei einer Sperrzone
 * @param addr Die Adresse welche geprüft werden soll (Anfang der Sperrzone)
 * @note Adresse wird auf PAGE_SIZE ausgerichtet 
 * @return 0 wenn es sich um keine Sperrzone handelt | Sonst anzahl an gesperrten PAGES */
uint64_t mempage_get_lock_size(uintptr_t addr);

/**
 * @brief Gibt an ob eine Virtuelle Adresse gemappt ist
 * @param virt_addr Die zu prüfende Virtuelle Adresse
 * @param cid Die virtuelle Kern ID gibt an auf welchen Kern geprüft werden soll
 * @return true wenn gemappt und verfügbar | false wenn nicht gemappt */
bool mempage_is_mapped(uintptr_t virt_addr, uint32_t cid);

/** 
 * @brief Zentrale MAP Funktion
 * @note Mappt einen angegebenen Bereich mit gewüsnchten Flags
 * @param virt_addr Die Virtuelle Adresse zum zugreifen
 * @param phys_addr Die Physische Adresse wo gelesen werden soll
 * @param length Die Länge des gewüsnchten Mappings
 * @param flags Die gewünschten Page Flags
 * @param cid Die Kern ID auf welcher gemappt werden soll */
void mempage_map(uintptr_t virt_addr, uintptr_t phys_addr, size_t length, uint64_t flags, uint32_t cid);

/**
 * @brief Unmappt einen angegebenen Bereich
 * @param virt_addr Die Virtuelle Adresse zum unmappen
 * @param length Die größe des zu unmappenden Bereichs
 * @param cid Die virtuelle Kern ID für welches unmappt werden soll */
void mempage_unmap(uintptr_t virt_addr, size_t length, uint32_t cid);

/**
 * @brief Lädt eine PML4 erneut für den Kern 
 * @param core_id Die virtuelle Kern ID */
void mempage_reload(uint32_t core_id);

/**
 * @brief Entsperrt einen angegebenen Bereich
 * @param start Die Startadresse vom Bereich welcher entsperrt werden soll 
 * @param length Die Lönge des Bereiches welcher entsperrt werden soll */
//void mempage_unlock_area(uintptr_t start, size_t length);