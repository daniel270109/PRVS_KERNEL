/* SMBIOS Main Treiber CODE 
 * Dieser Code ist Architekturunabhängig */

#include <drivers/stddi/stddi.h>
#include <std/stdlib.h>
#include <stdint.h>
#include "smbios_tables.h"
#include "smbios_cfg.h"
#include <arch/amd64//kernel//debug//serial.h>

#define _SIZEOF_TABLE(n) (sizeof(struct smbios_type##n))

#define _SC_STATEMENT_TABLE_STAT(n, min_length) \
    case n: { \
        smbios_n_tables++; \
        smbios_table_stats[n]++; \
        break; \
    }

#define _SC_STATEMENT_TABLE_LOAD(n, min_length) \
    case n: { \
        if (likely(smbios_load_table_basic(table_header, min_length))) smbios_tables_loaded |= (1ULL << n); \
        break; \
    }

/** 
 * Gibt an welche Tabellen schon geladen wurden in Bitmap Form
 * BIT 0-46: SMBIOS Tables 0-46
 * BIT 47: SMBIOS Entry Point 32 Bit
 * BIT 48: SMBIOS Entry Point 64 Bit
 * BIT 49: EXIT
 * BIT 50: NONACTIVE
*/
static uint64_t smbios_tables_loaded = 0;

// Non Active Counter
static uint32_t smbios_nonactive_counter = 0;

// Unknown Counter
static uint32_t smbios_unknown_counter = 0;

// SMBIOS Table Counter
static uint32_t smbios_n_tables = 1;

// +1 wegen dem End Table welcher Immer vorhanden sein muss

// Gibt die Adressen der SMBIOS Tabellen an für das public Interface
static uint64_t smbios_table_stats[128] = {0};

// Gibt an ob STAT geladen wurde und die Entry point Adresse sowie typ

/* BIT 0: LOADED
 * BIT 1: 64 BIT */
static uint8_t  smbios_stat_flags = 0;
uintptr_t smbios_entry_addr = 0; // Wird extern referenziert deswegen nicht static

/* Um mit den Tabellen umgehen zu können wird hier ein zwei Schritte verfahren benötigt
 * Schritt 1: Alle Tabellen zählen und die Statistik aufbauen
 * Schritt 2: Alle Tabellen tatsächlich laden*/

// EDIT 09.10.26: Um eine sichere Allokation zu gewährleisten werden im stat teil ebenfalls noch die MEMMAP
// Tabellen (diese umfassen Typ 19) geladen um die PBA zu prüfen und vervollständigen

// Prinzip: 
// Sobald es eine unstimmigkeit zwischen Limine und SMBIOS gibt
// wird eine Routine aufgerufen welche prüft ob es sich um einen
// noch nicht bekannten Bereich handelt
// Handelt es sich um einen in Limine nicht gesperten Bereich welcher aber
// in der SMBIOS Map gesperrt ist wird dieser ebenfalls gesperrt.
// Anderstherum wird nichts gemacht.

static inline bool smbios_load_table_basic(struct smbios_struct_header *table_header, size_t min_length){
    // Länge prüfen
    if (unlikely(table_header->length <= min_length)) {
        // Tabelle ist zu klein, SMBIOS Tabelle ist ungültig
        return false;
    }

    // Tabelle ist gültig, weitere Initialisierung kann hier erfolgen
    
    return true;
}


/* ------ MEMMAP TEIL ------ */

static inline void smbios_parse_type19(struct smbios_type19 *mms){

    // Start und End Adresse des Bereiches
    uint64_t saddr = 0, eaddr = 0;

    // Nach dem Typ sortieren
    if (likely(mms->header.length == 0x1F)){
        if (unlikely(mms->starting_address == 0xFFFFFFFF)) {saddr = mms->extended_starting_address; eaddr = mms->extended_ending_address;}
        else {saddr = (uint64_t) mms->starting_address; eaddr = (uint64_t) mms->ending_address;}
    } else if (unlikely(mms->header.length == 0x0F)) {
        saddr = mms->starting_address;
        eaddr = mms->ending_address;
    }

    // Defensiv Checken nach Fehlern
    if (unlikely(saddr == 0 | eaddr == 0)) _stddi_panic("SMBIOS BAD (TYPE 19 / 1 / 1)");
    if (unlikely(eaddr > saddr)) _stddi_panic("SMBIOS BAD (TYPE 19 / 1 / 2)");
    if (unlikely(saddr >= UINTPTR_MAX || eaddr >= UINTPTR_MAX)) _stddi_panic("SMBIOS BAD (TYPE 19 / 1 / 3)");

    // Wenn hier, dann kann davon ausgegangen werden dass es sich um einen 
    // gültigen Eintrag handelt

    _stddi_mempage_lock(saddr, (eaddr - saddr));
}


// Geht durch die SMBIOS Tables lädt sie (tables_address == Physisch sein)
static inline void smbios_load_tables_stat(uintptr_t tables_address){
    struct smbios_struct_header *table_header = OBJ(P2V(tables_address), struct smbios_struct_header);
    while (table_header->type != SMBIOS_TABLE_TYPE_END_OF_TABLE) {
        // Da einzelne Tabellen keine Checksumme haben können die Tabellen nicht 
        // einfach validiert werden ohne weiteres

        /* Das Prinzip zum validieren:
         * Von jeder Tabelle wird eine Minimalgröße erwartet, welche NICHT 0 ist. 
         * Dieser Fakt wird hier verwendet indem explizit gesetzt wird welche Tabelle welche größe
         * in der Niedrigesten Version haben.
         * Passt diese Prüfung überein wird die Tabelle geladen, sonst nicht. 
         * Deswegen die "Magic Numbers" hier im Code. */
        
        // Tabelle laden
        switch(table_header->type) {
            case 126: {
                // Inaktiv Type Table, einfach nur den Counter erhöhen und die Tabelle überspringen
                smbios_nonactive_counter++;
                smbios_n_tables++;
                smbios_tables_loaded |= (1ULL << 50);
                smbios_table_stats[126]++;
                break;
            }

            case 19: {
                smbios_n_tables++;
                smbios_table_stats[19]++;
                smbios_parse_type19(OBJ(table_header,struct smbios_type19));
                break;
            }

            // Größe ist drinne wegen Copy & Paste wird aber nicht aktiv verwendet in den defines somit kann sie einfach
            // ignoriert werden

            _SC_STATEMENT_TABLE_STAT(0, 0x12)
            _SC_STATEMENT_TABLE_STAT(1, 0x08)
            _SC_STATEMENT_TABLE_STAT(2, 0x08)
            _SC_STATEMENT_TABLE_STAT(3, 0x09)
            _SC_STATEMENT_TABLE_STAT(4, 0x1A)
            //_SC_STATEMENT_TABLE_STAT(5, _SIZEOF_TABLE(5)) Obsolent
           // _SC_STATEMENT_TABLE_STAT(6, _SIZEOF_TABLE(6)) Obsolent
            _SC_STATEMENT_TABLE_STAT(7, 0x0F)
            _SC_STATEMENT_TABLE_STAT(8, 0x09)
            _SC_STATEMENT_TABLE_STAT(9, 0x0C)
            //_SC_STATEMENT_TABLE_STAT(10, _SIZEOF_TABLE(10)) Obsolent
            _SC_STATEMENT_TABLE_STAT(11, 0x05)
            _SC_STATEMENT_TABLE_STAT(12, 0x05)
            _SC_STATEMENT_TABLE_STAT(13, 0x16)
            _SC_STATEMENT_TABLE_STAT(14, 0x05)
            _SC_STATEMENT_TABLE_STAT(15, 0x14)
            _SC_STATEMENT_TABLE_STAT(16, 0x0F)
            _SC_STATEMENT_TABLE_STAT(17, 0x15)
            _SC_STATEMENT_TABLE_STAT(18, 0x17)
            //_SC_STATEMENT_TABLE_STAT(19, 0x0F)
            _SC_STATEMENT_TABLE_STAT(20, 0x13)
            _SC_STATEMENT_TABLE_STAT(21, 0x07)
            _SC_STATEMENT_TABLE_STAT(22, 0x1A)
            _SC_STATEMENT_TABLE_STAT(23, 0x0D)
            _SC_STATEMENT_TABLE_STAT(24, 0x05)
            _SC_STATEMENT_TABLE_STAT(25, 0x09)
            _SC_STATEMENT_TABLE_STAT(26, 0x14)
            _SC_STATEMENT_TABLE_STAT(27, 0x0C)
            _SC_STATEMENT_TABLE_STAT(28, 0x14)
            _SC_STATEMENT_TABLE_STAT(29, 0x14)
            _SC_STATEMENT_TABLE_STAT(30, 0x06)
            _SC_STATEMENT_TABLE_STAT(32, 0x0B)
            _SC_STATEMENT_TABLE_STAT(33, 0x1F)
            _SC_STATEMENT_TABLE_STAT(34, 0x0B)
            _SC_STATEMENT_TABLE_STAT(35, 0x0B)
            _SC_STATEMENT_TABLE_STAT(36, 0x10)
            _SC_STATEMENT_TABLE_STAT(37, 0x07)
            _SC_STATEMENT_TABLE_STAT(38, 0x10)
            _SC_STATEMENT_TABLE_STAT(39, 0x10)
            _SC_STATEMENT_TABLE_STAT(40, 0x0B)
            _SC_STATEMENT_TABLE_STAT(41, 0x0B)
            _SC_STATEMENT_TABLE_STAT(42, 0x0B)
            _SC_STATEMENT_TABLE_STAT(43, 0x1F)
            _SC_STATEMENT_TABLE_STAT(44, 0x06)
            _SC_STATEMENT_TABLE_STAT(45, 24)
            _SC_STATEMENT_TABLE_STAT(46, 0x09)

            default: {
                // Unbekannte Tabelle, den Counter erhöhen und die Tabelle überspringen
                smbios_unknown_counter++;
                smbios_n_tables++;
                break;
            }

        }

        table_header = OBJ((ADDR(table_header)+table_header->length), struct smbios_struct_header);
    }
}

// Lädt einen 64 Bit SMBIOS Entry Point und prüft die Checksumme
static inline bool smbios_load64(struct smbios_entrypoint64 *entrypoint) {
    // Prüfen, ob die Checksumme korrekt ist
    if (unlikely(_stddi_checksum8_ok((uint8_t*)entrypoint, entrypoint->length) == false)) {
        // Checksumme ist nicht korrekt, SMBIOS Entry Point ist ungültig
        return false;
    }

    if (unlikely(entrypoint->major_version < SMBIOS_MIN_REVISION_MAJ || (entrypoint->major_version == SMBIOS_MIN_REVISION_MAJ && entrypoint->minor_version < SMBIOS_MIN_REVISION_MIN))) {
        // Revision ist kleiner als 2.6, SMBIOS Entry Point ist ungültig
        // Unter 2.6 fallen zu viele Features weg, die wir benötigen, daher ist es nicht sinnvoll den Treiber zu laden
        return false;
    }

    // Länge des SMBIOS Entry Points prüfen
    if (unlikely(entrypoint->length < SMBIOS_CHK_ENTRY64_LENGTH)) {
        // Länge ist kleiner als 0x18, SMBIOS Entry Point ist ungültig
        return false;
    }

    // Gültiger 64 Bit SMBIOS Entry Point, weitere Initialisierung kann hier erfolgen
    return true;
}

// Lädt den 32 Bit SMBIOS Entry Point und prüft die Checksumme
static inline bool smbios_load32(struct smbios_entrypoint32 *entrypoint) {
    // Prüfen, ob die Checksumme korrekt ist
    if (unlikely(_stddi_checksum8_ok((uint8_t*)entrypoint, entrypoint->length) == false)) {
        // Checksumme ist nicht korrekt, SMBIOS Entry Point ist ungültig
        return false;
    }

    // Nun geht es an das lustige

    // Einfach mal das schlimmste anehmen, dass SMBIOS komplett ungültig ist
    // Genau das sollte hier abgefangen werden bevor es an das wirkliche Laden der Tabellen geht

    // Saftey Check, ob die Revision des SMBIOS Entry Points >= 3.0 ist
    if (unlikely(entrypoint->major_version < SMBIOS_MIN_REVISION_MAJ || (entrypoint->major_version == SMBIOS_MIN_REVISION_MAJ && entrypoint->minor_version < SMBIOS_MIN_REVISION_MIN))) {
        // Revision ist kleiner als 2.6, SMBIOS Entry Point ist ungültig
        // Unter 2.6 fallen zu viele Features weg, die wir benötigen, daher ist es nicht sinnvoll den Treiber zu laden
        return false;
    }

    // Länge des SMBIOS Entry Points prüfen
    if (unlikely(entrypoint->length < SMBIOS_CHK_ENTRY32_LENGTH)) {
        // Länge ist kleiner als 0x18, SMBIOS Entry Point ist ungültig
        return false;
    }

    // Intermediate Anchor prüfen
    if (unlikely(memcmp(entrypoint->intermediate_anchor, "_DMI_", sizeof("_DMI_")) != 0)) {
        // Intermediate Anchor ist nicht "_DMI_", SMBIOS Entry Point ist ungültig
        return false;
    }

    // Hier muss einfach eiskalt angenommen werden, dass der SMBIOS Entry Point gültig ist, obwohl die Checksumme korrekt ist und die Revision >= 2.6 ist
    // Kann alles passieren wenn der Hersteller einen Bug im BIOS hat und die Checksumme korrekt ist, aber die Daten trotzdem falsch sind, 
    // aber dafür sind die ganzen Checks da, dass sowas nicht passiert, daher kann hier einfach angenommen werden, dass der SMBIOS Entry Point gültig ist

    // SMBIOS Entry Point ist gültig, weitere Initialisierung kann hier erfolgen

    smbios_load_tables_stat((entrypoint->structure_table_address));
    serial_printf("TABLES: %d", smbios_n_tables);
    return true;
}

// Main Init für den SMBIOS Treiber (statistic)
bool smbios_load_stat(uintptr_t entrypoint_address) {
    // Zuerst auf gültigen SMBIOS Entry Point prüfen
    if (unlikely(entrypoint_address == 0)) {
        // Kein gültiger SMBIOS Entry Point gefunden
        return false;
    }

    // SMBIOS Entry Point Struktur laden
    struct smbios_entrypoint32 *entrypoint = OBJ(P2V(entrypoint_address), struct smbios_entrypoint32);

    // Prüfen, ob es sich um einen gültigen SMBIOS Entry Point handelt
    if (memcmp(entrypoint->anchor, "_SM_", sizeof("_SM_")) == 0){
        // Vermutlicher 32 Bit SMBIOS Entry Point, prüfen ob checksum korrekt ist
        return smbios_load32(entrypoint);
    } else if (memcmp(entrypoint->anchor, "_SM3_", sizeof("_SM3_")) == 0){
        // Vermutlicher 64 Bit SMBIOS Entry Point, prüfen ob checksum korrekt ist
        return smbios_load64((struct smbios_entrypoint64*)entrypoint);
    } else {
        // Irgendwas, aber nicht das was wir hier brauchen
        return false;
    }
}