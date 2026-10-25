/* RSDP Parser 
 * Erstellt 13.10.26 09:06 (AM) 
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include <std/stdlib.h>
#include <std/defs.h>
#include "rsdp_tables.h"
#include <drivers/stddi/stddi.h>
#include <drivers/acpi/rsdp/rsdp.h>

/* ########################################
 * ############### HINWEIS ################
 * ########################################
 * !![ES MUSS BEI ANPASSUNG DES RSDPLOAD LOOPS AUF BEIDEN VERSION GEPRÜFT WERDEN        ]!!
 * !![ZWISCHEN RSDPLOAD64 UND RSDPLOAD32 DÜRFEN KEINE UNTERSCHIEDE SEIN                 ]!! */

/* ------ DEFINES / MAKROS ------- */

#define RSDP_MAX 77

#define _RSDPTABLES_REG(sig, id) {  \
    _rsdptables_stat[id]++;         \
    break;                          \
}

/* ------ STATISCHE RSSOURCEN --------- */

uint16_t _rsdptables_stat[RSDP_MAX] attr(aligned(8));
uint16_t _rsdpstat_n_warn  = 0;       // Warnungen welche später zum Problem werden könnten
uint16_t _rsdpstat_n_error = 0;       // Fehler in RSDP Tabellen
uint32_t _rsdptables_sig[RSDP_MAX] = {
    0x43495041, // APIC
    0x54524542, // BERT
    0x54524742, // BGRT
    0x4C454343, // CCEL
    0x50455043, // CPEP
    0x54445344, // DSDT
    0x54444345, // ECDT
    0x4A4E4945, // EINJ
    0x54535245, // ERST
    0x50434146, // FACP
    0x53434146, // FACS
    0x54445046, // FPDT
    0x54445447, // GTDT
    0x54534548, // HEST
    0x4353494D, // MISC
    0x5453504D, // MPST
    0x5449464E, // NFIT
    0x784D454F, // OEMx
    0x54434350, // PCCT
    0x54414850, // PHAT
    0x49544D50, // PMTI
    0x54545050, // PPTT
    0x54445350, // PSDT
    0x46534152, // RASF
    0x32534152, // RAS2
    0x54445352, // RSDT
    0x54534253, // SBST
    0x56454453, // SDEV
    0x54494C53, // SLIT
    0x54415253, // SRAT
    0x54445353, // SSDT
    0x4C4B5653, // SVKL
    0x54445358, // XSDT
    0x54534541, // AEST
    0x49444741, // AGDI
    0x544D5041, // APMT
    0x54414442, // BDAT
    0x544F4F42, // BOOT
    0x54444543, // CEDT
    0x54535243, // CRST
    0x50474244, // DBGP
    0x32474244, // DBG2
    0x52414D44, // DMAR
    0x4D545244, // DRTM
    0x52505444, // DTPR
    0x54445445, // ETDT
    0x54455048, // HPET
    0x54464249, // IBFT
    0x53524549, // IERS
    0x54524F49, // IORT
    0x53525649, // IVRS
    0x5059454B, // KEYP
    0x5449504C, // LPIT
    0x4746434D, // MCFG
    0x4948434D, // MCHI
    0x5053484D, // MHSP
    0x4D41504D, // MPAM
    0x4D44534D, // MSDM
    0x5446424E, // NBFT
    0x544D5250, // PRMT
    0x54524752, // RGRT
    0x49454453, // SDEI
    0x43494C53, // SLIC
    0x43525053, // SPRC
    0x494D5053, // SPMI
    0x4F415453, // STAO
    0x54465753, // SWFT
    0x41504354, // TCPA
    0x324D5054, // TPM2
    0x49464555, // UEFI
    0x54454157, // WAET
    0x54414457, // WDAT
    0x54444457, // WDDT
    0x54524457, // WDRT
    0x54425057, // WPBT
    0x544D5357, // WSMT
    0x564E4558, // XENV
};

// ACPI Table Register

// Failed/Incorrect table counter
uint64_t _rsdpstat_vftable_n = 0;

// Genereller RSDP Table Zähler
uint64_t _rsdpstat_table_n = 0;

/* ------- CODE -------- */

// RSDP V1 checken
static inline bool _rsdpchk_v1(rsdp_v1* v1){
    if (unlikely(v1->signature != 0x2052545020445352)) return false;
    if (unlikely(!_stddi_checksum8_ok(OBJ(v1, uint8_t), sizeof(rsdp_v1)))) return false;
    if (unlikely(v1->rsdt_address == 0)) return false;
    return true;
}

// RSDP V2 checken
static inline bool _rsdpchk_v2(rsdp_v2* v2){
    if (unlikely(v2->v1.signature != 0x2052545020445352)) return false;
    if (unlikely(v2->length == 0)) return false;
    if (unlikely(!_stddi_checksum8_ok(OBJ(v2, uint8_t), v2->length))) return false;
    if (unlikely(v2->xsdt_address == 0)) return false;
    return true;
}

// Tabellen Header Check
static inline bool _rsdpchk_hdr(acpi_header* header){
    if (unlikely(header == VNULL)) return false;
    if (unlikely(header->length < sizeof(acpi_header) || header->length > 0x000FFFFF))  return false;
    if (unlikely(!_stddi_checksum8_ok(OBJ(header, uint8_t), header->length))) return false;
    return true;
}

// Tabellen Sortierer (lädt tabellen) 32 BIT
static inline bool _rsdpload_loop32(rsdt* rsdt){
    // Table Check
    // Prüfe auf gültigkeit der Tabelle
    if (unlikely(!_stddi_mempage_test(ADDR(V2P(rsdt))))) return false;
    if (unlikely(rsdt->header.signature != 0x54445352)) return false;   // Ungültige Signatur
    if (unlikely(rsdt->header.length < 36)) return false;               // Also da krachts komplett
    if (unlikely(!_stddi_checksum8_ok(OBJ(rsdt, uint8_t), rsdt->header.length))) return false; // Falsche Checksum
    if (unlikely((ADDR(rsdt) & 15) != 0)) _rsdpstat_n_warn++;
    size_t curr = 0;                                    // Aktueller Index in der Tabellen Array
    size_t ntables = (rsdt->header.length - 36) / 4;    // Anzahl aller Tabellen

    if (unlikely(ntables == 0)) return false;
    //bool run = true; Nicht gebraucht

    // Dieser Loop durchsucht alle Tabellen
    while (curr < ntables) {
        // PRE CHECK
        if (unlikely(!_stddi_mempage_test((uintptr_t)rsdt->taddr[curr]))) goto _rsdpload_rerr;
        acpi_header* header = OBJ(P2V((uint64_t)rsdt->taddr[curr]), acpi_header);

        // Tabelle checken
        if (unlikely(!_rsdpchk_hdr(header))){
            // Ungültige Tabelle!
            // Hier muss ein Fail Safe implementiert werden welcher
            // Die kaputte Tabelle skipped
_rsdpload_rerr:
            _rsdpstat_vftable_n++;
            _rsdpstat_n_error++;
            curr++;
            continue;

            // Ab hier ist es die nächte Tabelle
        }

        switch (header->signature) {
            case 0x43495041: _RSDPTABLES_REG(0x43495041, RSDP_APIC); break; // APIC
            case 0x54524542: _RSDPTABLES_REG(0x54524542, RSDP_BERT); break; // BERT
            case 0x54524742: _RSDPTABLES_REG(0x54524742, RSDP_BGRT); break; // BGRT
            case 0x4C454343: _RSDPTABLES_REG(0x4C454343, RSDP_CCEL); break; // CCEL
            case 0x50455043: _RSDPTABLES_REG(0x50455043, RSDP_CPEP); break; // CPEP
            case 0x54445344: _RSDPTABLES_REG(0x54445344, RSDP_DSDT); break; // DSDT
            case 0x54444345: _RSDPTABLES_REG(0x54444345, RSDP_ECDT); break; // ECDT
            case 0x4A4E4945: _RSDPTABLES_REG(0x4A4E4945, RSDP_EINJ); break; // EINJ
            case 0x54535245: _RSDPTABLES_REG(0x54535245, RSDP_ERST); break; // ERST
            case 0x50434146: _RSDPTABLES_REG(0x50434146, RSDP_FACP); break; // FACP
            case 0x53434146: _RSDPTABLES_REG(0x53434146, RSDP_FACS); break; // FACS
            case 0x54445046: _RSDPTABLES_REG(0x54445046, RSDP_FPDT); break; // FPDT
            case 0x54445447: _RSDPTABLES_REG(0x54445447, RSDP_GTDT); break; // GTDT
            case 0x54534548: _RSDPTABLES_REG(0x54534548, RSDP_HEST); break; // HEST
            case 0x4353494D: _RSDPTABLES_REG(0x4353494D, RSDP_MISC); break; // MISC
            case 0x5453504D: _RSDPTABLES_REG(0x5453504D, RSDP_MPST); break; // MPST
            case 0x5449464E: _RSDPTABLES_REG(0x5449464E, RSDP_NFIT); break; // NFIT
            case 0x784D454F: _RSDPTABLES_REG(0x784D454F, RSDP_OEMx); break; // OEMx
            case 0x54434350: _RSDPTABLES_REG(0x54434350, RSDP_PCCT); break; // PCCT
            case 0x54414850: _RSDPTABLES_REG(0x54414850, RSDP_PHAT); break; // PHAT
            case 0x49544D50: _RSDPTABLES_REG(0x49544D50, RSDP_PMTI); break; // PMTI
            case 0x54545050: _RSDPTABLES_REG(0x54545050, RSDP_PPTT); break; // PPTT
            case 0x54445350: _RSDPTABLES_REG(0x54445350, RSDP_PSDT); break; // PSDT
            case 0x46534152: _RSDPTABLES_REG(0x46534152, RSDP_RASF); break; // RASF
            case 0x32534152: _RSDPTABLES_REG(0x32534152, RSDP_RAS2); break; // RAS2
            case 0x54445352: _RSDPTABLES_REG(0x54445352, RSDP_RSDT); break; // RSDT
            case 0x54534253: _RSDPTABLES_REG(0x54534253, RSDP_SBST); break; // SBST
            case 0x56454453: _RSDPTABLES_REG(0x56454453, RSDP_SDEV); break; // SDEV
            case 0x54494C53: _RSDPTABLES_REG(0x54494C53, RSDP_SLIT); break; // SLIT
            case 0x54415253: _RSDPTABLES_REG(0x54415253, RSDP_SRAT); break; // SRAT
            case 0x54445353: _RSDPTABLES_REG(0x54445353, RSDP_SSDT); break; // SSDT
            case 0x4C4B5653: _RSDPTABLES_REG(0x4C4B5653, RSDP_SVKL); break; // SVKL
            case 0x54445358: _RSDPTABLES_REG(0x54445358, RSDP_XSDT); break; // XSDT
            case 0x54534541: _RSDPTABLES_REG(0x54534541, RSDP_AEST); break; // AEST
            case 0x49444741: _RSDPTABLES_REG(0x49444741, RSDP_AGDI); break; // AGDI
            case 0x544D5041: _RSDPTABLES_REG(0x544D5041, RSDP_APMT); break; // APMT
            case 0x54414442: _RSDPTABLES_REG(0x54414442, RSDP_BDAT); break; // BDAT
            case 0x544F4F42: _RSDPTABLES_REG(0x544F4F42, RSDP_BOOT); break; // BOOT
            case 0x54444543: _RSDPTABLES_REG(0x54444543, RSDP_CEDT); break; // CEDT
            case 0x54535243: _RSDPTABLES_REG(0x54535243, RSDP_CRST); break; // CRST
            case 0x50474244: _RSDPTABLES_REG(0x50474244, RSDP_DBGP); break; // DBGP
            case 0x32474244: _RSDPTABLES_REG(0x32474244, RSDP_DBG2); break; // DBG2
            case 0x52414D44: _RSDPTABLES_REG(0x52414D44, RSDP_DMAR); break; // DMAR
            case 0x4D545244: _RSDPTABLES_REG(0x4D545244, RSDP_DRTM); break; // DRTM
            case 0x52505444: _RSDPTABLES_REG(0x52505444, RSDP_DTPR); break; // DTPR
            case 0x54445445: _RSDPTABLES_REG(0x54445445, RSDP_ETDT); break; // ETDT
            case 0x54455048: _RSDPTABLES_REG(0x54455048, RSDP_HPET); break; // HPET
            case 0x54464249: _RSDPTABLES_REG(0x54464249, RSDP_IBFT); break; // IBFT
            case 0x53524549: _RSDPTABLES_REG(0x53524549, RSDP_IERS); break; // IERS
            case 0x54524F49: _RSDPTABLES_REG(0x54524F49, RSDP_IORT); break; // IORT
            case 0x53525649: _RSDPTABLES_REG(0x53525649, RSDP_IVRS); break; // IVRS
            case 0x5059454B: _RSDPTABLES_REG(0x5059454B, RSDP_KEYP); break; // KEYP
            case 0x5449504C: _RSDPTABLES_REG(0x5449504C, RSDP_LPIT); break; // LPIT
            case 0x4746434D: _RSDPTABLES_REG(0x4746434D, RSDP_MCFG); break; // MCFG
            case 0x4948434D: _RSDPTABLES_REG(0x4948434D, RSDP_MCHI); break; // MCHI
            case 0x5053484D: _RSDPTABLES_REG(0x5053484D, RSDP_MHSP); break; // MHSP
            case 0x4D41504D: _RSDPTABLES_REG(0x4D41504D, RSDP_MPAM); break; // MPAM
            case 0x4D44534D: _RSDPTABLES_REG(0x4D44534D, RSDP_MSDM); break; // MSDM
            case 0x5446424E: _RSDPTABLES_REG(0x5446424E, RSDP_NBFT); break; // NBFT
            case 0x544D5250: _RSDPTABLES_REG(0x544D5250, RSDP_PRMT); break; // PRMT
            case 0x54524752: _RSDPTABLES_REG(0x54524752, RSDP_RGRT); break; // RGRT
            case 0x49454453: _RSDPTABLES_REG(0x49454453, RSDP_SDEI); break; // SDEI
            case 0x43494C53: _RSDPTABLES_REG(0x43494C53, RSDP_SLIC); break; // SLIC
            case 0x43525053: _RSDPTABLES_REG(0x43525053, RSDP_SPRC); break; // SPRC
            case 0x494D5053: _RSDPTABLES_REG(0x494D5053, RSDP_SPMI); break; // SPMI
            case 0x4F415453: _RSDPTABLES_REG(0x4F415453, RSDP_STAO); break; // STAO
            case 0x54465753: _RSDPTABLES_REG(0x54465753, RSDP_SWFT); break; // SWFT
            case 0x41504354: _RSDPTABLES_REG(0x41504354, RSDP_TCPA); break; // TCPA
            case 0x324D5054: _RSDPTABLES_REG(0x324D5054, RSDP_TPM2); break; // TPM2
            case 0x49464555: _RSDPTABLES_REG(0x49464555, RSDP_UEFI); break; // UEFI
            case 0x54454157: _RSDPTABLES_REG(0x54454157, RSDP_WAET); break; // WAET
            case 0x54414457: _RSDPTABLES_REG(0x54414457, RSDP_WDAT); break; // WDAT
            case 0x54444457: _RSDPTABLES_REG(0x54444457, RSDP_WDDT); break; // WDDT
            case 0x54524457: _RSDPTABLES_REG(0x54524457, RSDP_WDRT); break; // WDRT
            case 0x54425057: _RSDPTABLES_REG(0x54425057, RSDP_WPBT); break; // WPBT
            case 0x544D5357: _RSDPTABLES_REG(0x544D5357, RSDP_WSMT); break; // WSMT
            case 0x564E4558: _RSDPTABLES_REG(0x564E4558, RSDP_XENV); break; // XENV
            default: break; // Unbekannte Tabelle 
        }

        // Eine Tabelle weiterspringen
        curr++;
    }

    // Wird hier gesetzt damit vom aktiven Loop aus nicht auf den BSS
    // Speicher zugegriffen werden muss
    _rsdpstat_table_n = ntables;

    // Nur hier wurde die Tabelle erfolgreich geladen
    return true;
}

// Tabellen Sortierer (lädt tabellen) 64 BIT
static inline bool _rsdpload_loop64(xsdt* xsdt){
    // Table Check
    // Prüfe auf gültigkeit der Tabelle
    if (unlikely(xsdt->header.signature != 0x54445358)) return false;   // Ungültige Signatur
    if (unlikely(xsdt->header.length < 36)) return false;               // Also da krachts komplett
    if (unlikely(!_stddi_checksum8_ok(OBJ(xsdt, uint8_t), xsdt->header.length))) return false; // Falsche Checksum
    if (unlikely((ADDR(xsdt) & 15) != 0)) _rsdpstat_n_warn++;

    // Wenn das hier alles bestanden wurde (was ja idealerweise der Fall ist)
    // dann gehts weiter mit der Enumeration

    size_t curr = 0;                                    // Aktueller Index in der Tabellen Array
    size_t ntables = (xsdt->header.length - 36) / 8;    // Anzahl aller Tabellen

    if (unlikely(ntables == 0)) return false;


    //bool run = true; Wird garnicht gebraucht

    // Dieser Loop durchsucht alle Tabellen
    while (curr < ntables) {
        // PRE CHECK
        if (unlikely(!_stddi_mempage_test((uintptr_t)xsdt->taddr[curr]))) goto _rsdpload_xerr;
        acpi_header* header = OBJ(P2V(xsdt->taddr[curr]), acpi_header);
        

        // Tabelle checken
        if (unlikely(!_rsdpchk_hdr(header))){
            // Ungültige Tabelle!
            // (Der Tabelle sollte natürlich nicht mehr getraut werden)
            // Hier muss ein Fail Safe implementiert werden welcher
            // Die kaputte Tabelle skipped
_rsdpload_xerr:
            _rsdpstat_vftable_n++;
            _rsdpstat_n_error++;
            curr++;
            continue;

            // Ab hier ist es die nächte Tabelle
        }

        switch (header->signature) {
            case 0x43495041: _RSDPTABLES_REG(0x43495041, RSDP_APIC); break; // APIC
            case 0x54524542: _RSDPTABLES_REG(0x54524542, RSDP_BERT); break; // BERT
            case 0x54524742: _RSDPTABLES_REG(0x54524742, RSDP_BGRT); break; // BGRT
            case 0x4C454343: _RSDPTABLES_REG(0x4C454343, RSDP_CCEL); break; // CCEL
            case 0x50455043: _RSDPTABLES_REG(0x50455043, RSDP_CPEP); break; // CPEP
            case 0x54445344: _RSDPTABLES_REG(0x54445344, RSDP_DSDT); break; // DSDT
            case 0x54444345: _RSDPTABLES_REG(0x54444345, RSDP_ECDT); break; // ECDT
            case 0x4A4E4945: _RSDPTABLES_REG(0x4A4E4945, RSDP_EINJ); break; // EINJ
            case 0x54535245: _RSDPTABLES_REG(0x54535245, RSDP_ERST); break; // ERST
            case 0x50434146: _RSDPTABLES_REG(0x50434146, RSDP_FACP); break; // FACP
            case 0x53434146: _RSDPTABLES_REG(0x53434146, RSDP_FACS); break; // FACS
            case 0x54445046: _RSDPTABLES_REG(0x54445046, RSDP_FPDT); break; // FPDT
            case 0x54445447: _RSDPTABLES_REG(0x54445447, RSDP_GTDT); break; // GTDT
            case 0x54534548: _RSDPTABLES_REG(0x54534548, RSDP_HEST); break; // HEST
            case 0x4353494D: _RSDPTABLES_REG(0x4353494D, RSDP_MISC); break; // MISC
            case 0x5453504D: _RSDPTABLES_REG(0x5453504D, RSDP_MPST); break; // MPST
            case 0x5449464E: _RSDPTABLES_REG(0x5449464E, RSDP_NFIT); break; // NFIT
            case 0x784D454F: _RSDPTABLES_REG(0x784D454F, RSDP_OEMx); break; // OEMx
            case 0x54434350: _RSDPTABLES_REG(0x54434350, RSDP_PCCT); break; // PCCT
            case 0x54414850: _RSDPTABLES_REG(0x54414850, RSDP_PHAT); break; // PHAT
            case 0x49544D50: _RSDPTABLES_REG(0x49544D50, RSDP_PMTI); break; // PMTI
            case 0x54545050: _RSDPTABLES_REG(0x54545050, RSDP_PPTT); break; // PPTT
            case 0x54445350: _RSDPTABLES_REG(0x54445350, RSDP_PSDT); break; // PSDT
            case 0x46534152: _RSDPTABLES_REG(0x46534152, RSDP_RASF); break; // RASF
            case 0x32534152: _RSDPTABLES_REG(0x32534152, RSDP_RAS2); break; // RAS2
            case 0x54445352: _RSDPTABLES_REG(0x54445352, RSDP_RSDT); break; // RSDT
            case 0x54534253: _RSDPTABLES_REG(0x54534253, RSDP_SBST); break; // SBST
            case 0x56454453: _RSDPTABLES_REG(0x56454453, RSDP_SDEV); break; // SDEV
            case 0x54494C53: _RSDPTABLES_REG(0x54494C53, RSDP_SLIT); break; // SLIT
            case 0x54415253: _RSDPTABLES_REG(0x54415253, RSDP_SRAT); break; // SRAT
            case 0x54445353: _RSDPTABLES_REG(0x54445353, RSDP_SSDT); break; // SSDT
            case 0x4C4B5653: _RSDPTABLES_REG(0x4C4B5653, RSDP_SVKL); break; // SVKL
            case 0x54445358: _RSDPTABLES_REG(0x54445358, RSDP_XSDT); break; // XSDT
            case 0x54534541: _RSDPTABLES_REG(0x54534541, RSDP_AEST); break; // AEST
            case 0x49444741: _RSDPTABLES_REG(0x49444741, RSDP_AGDI); break; // AGDI
            case 0x544D5041: _RSDPTABLES_REG(0x544D5041, RSDP_APMT); break; // APMT
            case 0x54414442: _RSDPTABLES_REG(0x54414442, RSDP_BDAT); break; // BDAT
            case 0x544F4F42: _RSDPTABLES_REG(0x544F4F42, RSDP_BOOT); break; // BOOT
            case 0x54444543: _RSDPTABLES_REG(0x54444543, RSDP_CEDT); break; // CEDT
            case 0x54535243: _RSDPTABLES_REG(0x54535243, RSDP_CRST); break; // CRST
            case 0x50474244: _RSDPTABLES_REG(0x50474244, RSDP_DBGP); break; // DBGP
            case 0x32474244: _RSDPTABLES_REG(0x32474244, RSDP_DBG2); break; // DBG2
            case 0x52414D44: _RSDPTABLES_REG(0x52414D44, RSDP_DMAR); break; // DMAR
            case 0x4D545244: _RSDPTABLES_REG(0x4D545244, RSDP_DRTM); break; // DRTM
            case 0x52505444: _RSDPTABLES_REG(0x52505444, RSDP_DTPR); break; // DTPR
            case 0x54445445: _RSDPTABLES_REG(0x54445445, RSDP_ETDT); break; // ETDT
            case 0x54455048: _RSDPTABLES_REG(0x54455048, RSDP_HPET); break; // HPET
            case 0x54464249: _RSDPTABLES_REG(0x54464249, RSDP_IBFT); break; // IBFT
            case 0x53524549: _RSDPTABLES_REG(0x53524549, RSDP_IERS); break; // IERS
            case 0x54524F49: _RSDPTABLES_REG(0x54524F49, RSDP_IORT); break; // IORT
            case 0x53525649: _RSDPTABLES_REG(0x53525649, RSDP_IVRS); break; // IVRS
            case 0x5059454B: _RSDPTABLES_REG(0x5059454B, RSDP_KEYP); break; // KEYP
            case 0x5449504C: _RSDPTABLES_REG(0x5449504C, RSDP_LPIT); break; // LPIT
            case 0x4746434D: _RSDPTABLES_REG(0x4746434D, RSDP_MCFG); break; // MCFG
            case 0x4948434D: _RSDPTABLES_REG(0x4948434D, RSDP_MCHI); break; // MCHI
            case 0x5053484D: _RSDPTABLES_REG(0x5053484D, RSDP_MHSP); break; // MHSP
            case 0x4D41504D: _RSDPTABLES_REG(0x4D41504D, RSDP_MPAM); break; // MPAM
            case 0x4D44534D: _RSDPTABLES_REG(0x4D44534D, RSDP_MSDM); break; // MSDM
            case 0x5446424E: _RSDPTABLES_REG(0x5446424E, RSDP_NBFT); break; // NBFT
            case 0x544D5250: _RSDPTABLES_REG(0x544D5250, RSDP_PRMT); break; // PRMT
            case 0x54524752: _RSDPTABLES_REG(0x54524752, RSDP_RGRT); break; // RGRT
            case 0x49454453: _RSDPTABLES_REG(0x49454453, RSDP_SDEI); break; // SDEI
            case 0x43494C53: _RSDPTABLES_REG(0x43494C53, RSDP_SLIC); break; // SLIC
            case 0x43525053: _RSDPTABLES_REG(0x43525053, RSDP_SPRC); break; // SPRC
            case 0x494D5053: _RSDPTABLES_REG(0x494D5053, RSDP_SPMI); break; // SPMI
            case 0x4F415453: _RSDPTABLES_REG(0x4F415453, RSDP_STAO); break; // STAO
            case 0x54465753: _RSDPTABLES_REG(0x54465753, RSDP_SWFT); break; // SWFT
            case 0x41504354: _RSDPTABLES_REG(0x41504354, RSDP_TCPA); break; // TCPA
            case 0x324D5054: _RSDPTABLES_REG(0x324D5054, RSDP_TPM2); break; // TPM2
            case 0x49464555: _RSDPTABLES_REG(0x49464555, RSDP_UEFI); break; // UEFI
            case 0x54454157: _RSDPTABLES_REG(0x54454157, RSDP_WAET); break; // WAET
            case 0x54414457: _RSDPTABLES_REG(0x54414457, RSDP_WDAT); break; // WDAT
            case 0x54444457: _RSDPTABLES_REG(0x54444457, RSDP_WDDT); break; // WDDT
            case 0x54524457: _RSDPTABLES_REG(0x54524457, RSDP_WDRT); break; // WDRT
            case 0x54425057: _RSDPTABLES_REG(0x54425057, RSDP_WPBT); break; // WPBT
            case 0x544D5357: _RSDPTABLES_REG(0x544D5357, RSDP_WSMT); break; // WSMT
            case 0x564E4558: _RSDPTABLES_REG(0x564E4558, RSDP_XENV); break; // XENV
            default: break; // Unbekannte Tabelle 
        }

        // Eine Tabelle weiterspringen
        curr++;
    }

    // Wird hier gesetzt damit vom aktiven Loop aus nicht auf den BSS
    // Speicher zugegriffen werden muss
    _rsdpstat_table_n = ntables;

    // Nur hier wurde die Tabelle erfolgreich geladen
    return true;
}


// RSDP v1 laden
static inline bool _rsdpload_v1(rsdp_v1* v1){
    // Prüfen ob es sich um eine gültige RSDP v1 handelt
    if (unlikely(!_rsdpchk_v1(v1))) return false;

    // RSDP Load Loop
    // Schleife laden
    return _rsdpload_loop32(OBJ(P2V((uint64_t)v1->rsdt_address), rsdt));
}

// RSDP v2 laden
static inline bool _rsdpload_v2(rsdp_v2* v2){
    // Prüfen ob es sich um eine gültige RSDP v2 handelt
    if (unlikely(!_rsdpchk_v2(v2))) return false;

    // RSDP Load Loop
    // Schleife laden (von V2)
    return _rsdpload_loop64(OBJ(P2V(v2->xsdt_address), xsdt));
}

// Lädt die RSDP 
bool rsdp_load_entry(uintptr_t phys_addr){
    // Die Adresse ist Physisch um hier leichter zu erkenn ob es sich um eine 
    // Fehlerhafte Adresse handelt
    // Das würde auch mit Virtuell gehen, aber halt nicht so leicht ausehen
    if (unlikely(phys_addr == 0)) return false;

    // Nun ist die Adresse nicht 0, das ist sicher.
    // Was nicht sicher ist, ist ob es sich wirklich um die korrekte RSDP handelt
    // Was jetzt geprüft werden muss:
    // - RSDP Signatur "RSD PTR " (genau 8 chars)
    // Checksumme

    // EDIT: Mempage check
    if (unlikely(!_stddi_mempage_test(phys_addr))) return false;

    // Phys addr zu Virtuell umwandeln
    phys_addr = P2V(phys_addr);

    // Nun laden (wir gehen davon aus dass es sich zuerst um eine RSDP v1 handelt)
    rsdp_v1* v1 = OBJ(phys_addr, rsdp_v1);

    // Ab hier nach Version der RSDP abspalten
    if (likely(v1->revision <= 1)) return _rsdpload_v1(v1);
    else return _rsdpload_v2(OBJ(v1, rsdp_v2));
}