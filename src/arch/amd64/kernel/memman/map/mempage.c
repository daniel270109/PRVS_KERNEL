#include <std/stdlib.h>
#include <std/defs.h>
#include <arch/amd64//kernel/memman/allocs/pgalloc.h>
#include <stddef.h>
#include <stdint.h>
#include <arch/amd64/kernel/device/hw_info.h>
#include <arch/amd64/kernel/memman/map/mempage.h>
#include <arch/amd64/kernel/std.h>
#include <kernel/boot/limine.h>
#include <arch/amd64/kernel/debug/serial.h>

/* AMD64 Paging API 
 * Architekturabhängiges Paging für die AMD64 Architektur
 * Dieser Code ist Teil des MEMPAGE Systems und beinhaltet ebenfalls Funktionen
 * aus dem mempage header welcher architekturunabhängig läuft
 * Natürlich werden die Funktionen hier mit der AMD64 VAPI implementiert
 *
 * 06.08.26 14:35 */

#define PML4_IDX(v) (((v) >> 39) & 0x1FF)
#define PDPT_IDX(v) (((v) >> 30) & 0x1FF)
#define PD_IDX(v)   (((v) >> 21) & 0x1FF)
#define PT_IDX(v)   (((v) >> 12) & 0x1FF)
#define PAGE_1G 0x40000000ULL
#define PAGE_2M 0x200000ULL
#define PAGE_4K 0x1000ULL

static volatile struct limine_kernel_address_request kernel_address_request = {
    .id = LIMINE_KERNEL_ADDRESS_REQUEST,
    .revision = 0
};

/* Statisch allokierte PML4 Tabellen */
static uint64_t* mempml4s[MAX_CORES];

static inline void load_cr3(uint64_t pml4_addr) {
    asm("mov %0, %%cr3" : : "r"(pml4_addr) : "memory");
}

//static inline uintptr_t read_cr3(void) {
//    uintptr_t cr3;
//    asm("mov %%cr3, %0" : "=r"(cr3));
//    return cr3;
//}

static inline void copy_limine(uint64_t* dest, uint64_t* src) {
    for (size_t i = 0; i < 512; i++) {
        dest[i] = src[i];
    }
}

// Splitet eine 1GB Page zu 2 MB Pages auf (NUR AUS mempage map funktionen aufrufen) (PAT BUG BIT 12)
static inline void mempage_s1g(uintptr_t virt_addr, uint64_t* pml4){
    uint64_t pml4_e = pml4[PML4_IDX(virt_addr)];
    uint16_t pdpt_idx = PDPT_IDX(virt_addr);
    if (unlikely(!(pml4_e & MEMPAGE_P))) return;
    uint64_t* pdpt = OBJ(P2V(pml4_e & ~0xFFFULL), uint64_t);
    uint64_t pdpt_e = pdpt[pdpt_idx];
    if (unlikely(!(pdpt_e & MEMPAGE_P) || !(pdpt_e & MEMPAGE_PS))) return; // nichts zu splitten
    uint64_t phys_base = pdpt_e & ~0x3FFFFFFFULL;   // Basis AUS dem Eintrag, nicht von aussen
    uint64_t flags     = pdpt_e & 0xFFFULL & ~MEMPAGE_PS; // bestehende Flags uebernehmen, PS raus (Ziel ist PD mit einzelnen 2M-PS-Eintraegen, siehe unten)
    // In der PDPT muss das Page Size Bit entfernt werden
    // und eine PD muss alloziert werden über den Page Allokator
    pdpt[pdpt_idx] = 0;
    uint64_t* pd = OBJ(P2V(pgalloc(sizeof(uint64_t) * 512)), uint64_t);
    if (unlikely(pd == VNULL)) kpanic("Memory allocation for a PD at the s1g split failed. Either the kernel is bad or your system is bad.");
    memset(pd, 0, sizeof(uint64_t) * 512);

    for (uint16_t pdi = 0; pdi < 512; pdi++){
        pd[pdi] = phys_base | flags | MEMPAGE_PS;
        phys_base += 0x200000;
    }

    pdpt[pdpt_idx] = V2P(pd) | MEMPAGE_P | MEMPAGE_RW;
    uintptr_t base = virt_addr & ~0x3FFFFFFFULL;
    for (uintptr_t a = base; a < base + 0x40000000ULL; a += 0x200000ULL) asm("invlpg (%0)" :: "r"(a) : "memory");
}

// Splitet eine 2MB Page zu 4KB Pages auf (NUR AUS mempage map funktionen aufrufen) (PAT BUG BIT 12)
static inline void mempage_s2m(uintptr_t virt_addr, uint64_t* pml4){
    uint64_t pml4_e = pml4[PML4_IDX(virt_addr)];
    uint16_t pdpt_idx = PDPT_IDX(virt_addr);
    uint16_t pd_idx = PD_IDX(virt_addr);
    if (unlikely(!(pml4_e & MEMPAGE_P))) return;
    uint64_t* pdpt = OBJ(P2V(pml4_e & ~0xFFFULL), uint64_t);
    uint64_t pdpt_e = pdpt[pdpt_idx];
    if (unlikely(!(pdpt_e & MEMPAGE_P))) return; // nichts zu splitten
    if (unlikely((pdpt_e & MEMPAGE_PS))) {mempage_s1g(virt_addr, pml4); pdpt_e = pdpt[pdpt_idx];}
    uint64_t* pd = OBJ(P2V(pdpt_e & ~0xFFFULL), uint64_t);
    uint64_t pd_e= pd[pd_idx];
    if (unlikely(!(pd_e & MEMPAGE_P) || !(pd_e & MEMPAGE_PS))) return; // nichts zu splitten
    uint64_t phys_base = pd_e & ~0x1FFFFFULL;   // Basis AUS dem Eintrag
    uint64_t flags     = pd_e & 0xFFFULL & ~MEMPAGE_PS;

    // Eine PT allozieren
    uint64_t* pt = OBJ(P2V(pgalloc((sizeof(uint64_t)*512))), uint64_t);
    if (unlikely(pt == VNULL)) kpanic("Your Memory has now run out at a page splitting Process. This is not good. Hard Reboot please");
    for (uint16_t pti = 0; pti < 512; pti++){
        pt[pti] = phys_base | flags;
        phys_base += 4096;
    }

    pd[pd_idx] = V2P(pt) | MEMPAGE_P | MEMPAGE_RW;
    uintptr_t base = virt_addr & ~0x1FFFFFULL;
    for (uintptr_t a = base; a < base + 0x200000ULL; a += 0x1000ULL) asm("invlpg (%0)" :: "r"(a) : "memory");
}

// Mappt eine 1GB Page in die PML4 Tabelle des angegebenen Kerns
static inline void mempage_m1g(uintptr_t virt_addr, uintptr_t phys_addr, uint64_t flags, uint32_t core_id) {
    if (unlikely(core_id >= MAX_CORES)) kpanic("Core ID exceeds maximum cores supported by the kernel! You should use the virtual core ID instead of the physical core ID for this function.");
    uint16_t pml4_idx = PML4_IDX(virt_addr);
    uint16_t pdpt_idx = PDPT_IDX(virt_addr);

    // PML4 Eintrag holen
    uint64_t* pml4 = mempml4s[core_id];
    if (unlikely(pml4 == NULL)) kpanic("PML4 for this core is not initialized! Call mempage_load first. (AT mempage_m1g)");
    uint64_t pml4_entry = pml4[pml4_idx];

    // PDPT Eintrag holen oder erstellen
    uint64_t* pdpt;
    if (pml4_entry & MEMPAGE_P) {
        pdpt = OBJ(P2V(pml4_entry & ~0xFFFULL), uint64_t);
    } else {
        pdpt = OBJ(P2V(pgalloc(sizeof(uint64_t) * 512)), uint64_t);
        memset(pdpt, 0, sizeof(uint64_t) * 512);
        pml4[pml4_idx] = ((V2P(pdpt) & ~0xFFFULL)) | MEMPAGE_P | MEMPAGE_RW;
    }

    // PDPT Eintrag setzen
    pdpt[pdpt_idx] = (phys_addr & ~0x3FFFFFFFULL) | flags | MEMPAGE_PS; // 1GB Page
}

// Mapt eine 2MB Page in der PML4 des angegebenen Kerns
static inline void mempage_m2m(uintptr_t virt_addr, uintptr_t phys_addr, uint64_t flags, uint32_t core_id) {
    if (unlikely(core_id >= MAX_CORES)) kpanic("Core ID exceeds maximum cores supported by the kernel! You should use the virtual core ID instead of the physical core ID for this function.");
    uint16_t pml4_idx = PML4_IDX(virt_addr);
    uint16_t pdpt_idx = PDPT_IDX(virt_addr);
    uint16_t pd_idx   = PD_IDX(virt_addr);
    // Das sind unsere Indexes die für diese Seite gemappt werden müssen
    // Fange an zu traversieren
    uint64_t* pml4  = mempml4s[core_id];    // PML4 des Zielkerns
    if (unlikely(pml4 == NULL)) kpanic("PML4 for this core is not initialized! Call mempage_load first. (AT mempage_m2m)");
    uint64_t pml4_e = pml4[pml4_idx];       // PML4 Eintrag des Zielkerns und Zieladresse

    // Prüfe ob eine PDPT vorhanden ist via PRESENT Bit
    uint64_t* pdpt  = OBJ(P2V(pml4_e & ~0xFFFULL), uint64_t);
    if (unlikely(!(pml4_e & MEMPAGE_P))){
        // Keine PDPT -> es handelt sich wohl um eine komplett neue Adresse
        // PDPT Allozieren via pgalloc
        
        pdpt = OBJ(P2V(pgalloc((sizeof(uint64_t)*512))), uint64_t);
        if (unlikely(pdpt == VNULL)) kpanic("OH SHI! The Kernel crashed on Mapping at a 2MB Page (at creation of PDPT)! Threses something wrong here :(");
        memset(pdpt, 0, (sizeof(uint64_t)*512));
        // Ab hier solle es eine neue PDPT geben
        pml4[pml4_idx] = ADDR(V2P(pdpt)) | MEMPAGE_P | MEMPAGE_RW;
    }

    // Jetzt haben wir die PDPT für die gebraucht PD
    // Nun gehen wir in die PD und mappen diese
    uint64_t pdpt_e = pdpt[pdpt_idx];
    if (pdpt_e & MEMPAGE_PS) {mempage_s1g(virt_addr, pml4); pdpt_e = pdpt[pdpt_idx];}
    uint64_t* pd    = OBJ(P2V(pdpt_e & ~0xFFFULL), uint64_t);
    if (unlikely(!(pdpt_e & MEMPAGE_P))){
        // Keine PD -> es handelt sich wohl um eine komplett neue Adresse
        // PD Allozieren via pgalloc
        pd = OBJ(P2V(pgalloc((sizeof(uint64_t)*512))), uint64_t);
        if (unlikely(pd == VNULL)) kpanic("OH SHI! The Kernel crashed on Mapping at a 2MB Page (at creation of PD)! Threses something wrong here :(");
        memset(pd, 0, (sizeof(uint64_t)*512));
        // Ab hier solle es eine neue PDPT geben
        pdpt[pdpt_idx] = ADDR(V2P(pd)) | MEMPAGE_RW | MEMPAGE_P;
    }

    // Nun sollte es eine PD geben die wir verwenden können
    pd[pd_idx] = phys_addr | flags | MEMPAGE_PS;
}

// Mappt eine 4KB Page für den angegebenen Kern
static inline void mempage_m4k(uintptr_t virt_addr, uintptr_t phys_addr, uint64_t flags, uint32_t core_id) {
    if (unlikely(core_id >= MAX_CORES)) kpanic("Core ID exceeds maximum cores supported by the kernel! You should use the virtual core ID instead of the physical core ID for this function.");
    uint16_t pml4_idx = PML4_IDX(virt_addr);
    uint16_t pdpt_idx = PDPT_IDX(virt_addr);
    uint16_t pd_idx   = PD_IDX(virt_addr);
    uint16_t pt_idx   = PT_IDX(virt_addr);
    // Das sind unsere Indexes die für diese Seite gemappt werden müssen
    // Fange an zu traversieren
    uint64_t* pml4  = mempml4s[core_id];    // PML4 des Zielkerns
    if (unlikely(pml4 == NULL)) kpanic("PML4 for this core is not initialized! Call mempage_load first. (AT mempage_m4k)");
    uint64_t pml4_e = pml4[pml4_idx];       // PML4 Eintrag des Zielkerns und Zieladresse

    // Prüfe ob eine PDPT vorhanden ist via PRESENT Bit
    uint64_t* pdpt  = OBJ(P2V(pml4_e & ~0xFFFULL), uint64_t);
    if (unlikely(!(pml4_e & MEMPAGE_P))){
        // Keine PDPT -> es handelt sich wohl um eine komplett neue Adresse
        // PDPT Allozieren via pgalloc
        pdpt = OBJ(P2V(pgalloc((sizeof(uint64_t)*512))), uint64_t);
        if (unlikely(pdpt == VNULL)) kpanic("OH SHI! The Kernel crashed on Mapping at a 4K Page (at creation of PDPT)! Threses something wrong here :(");
        memset(pdpt, 0, (sizeof(uint64_t)*512));
        // Ab hier solle es eine neue PDPT geben
        pml4[pml4_idx] = ADDR(V2P(pdpt)) | MEMPAGE_P | MEMPAGE_RW;
    }

    // Jetzt haben wir die PDPT für die gebraucht PD
    // Nun gehen wir in die PD und mappen diese
    uint64_t pdpt_e = pdpt[pdpt_idx];
    if (pdpt_e & MEMPAGE_PS) {mempage_s1g(virt_addr, pml4); pdpt_e = pdpt[pdpt_idx];}
    uint64_t* pd    = OBJ(P2V(pdpt_e & ~0xFFFULL), uint64_t);
    if (unlikely(!(pdpt_e & MEMPAGE_P))){
        // Keine PD -> es handelt sich wohl um eine komplett neue Adresse
        // PD Allozieren via pgalloc
        pd = OBJ(P2V(pgalloc((sizeof(uint64_t)*512))), uint64_t);
        if (unlikely(pd == VNULL)) kpanic("OH SHI! The Kernel crashed on Mapping at a 4K Page (at creation of PD)! Threses something wrong here :(");
        memset(pd, 0, (sizeof(uint64_t)*512));
        // Ab hier solle es eine neue PD geben
        pdpt[pdpt_idx] = ADDR(V2P(pd)) | flags;
    }

    // Nun sollte es eine PD geben die wir verwenden können
    uint64_t pd_e = pd[pd_idx];
    if (pd_e & MEMPAGE_PS) {mempage_s2m(virt_addr, pml4); pd_e = pd[pd_idx];}
    uint64_t* pt = OBJ(P2V(pd_e & ~0xFFFULL), uint64_t);
    if (unlikely(!(pd_e & MEMPAGE_P))){
        // Keine PT -> es handelt sich wohl um eine komplett neue Adresse
        // PT Allozieren via pgalloc
        
        pt = OBJ(P2V(pgalloc((sizeof(uint64_t)*512))), uint64_t);
        if (unlikely(pt == VNULL)) kpanic("OH SHI! The Kernel crashed on Mapping at a 4K Page (at creation of PT)! Threses something wrong here :(");
        memset(pt, 0, (sizeof(uint64_t)*512));
        // Ab hier solle es eine neue PT geben
        pd[pd_idx] = ADDR(V2P(pt)) | MEMPAGE_P | MEMPAGE_RW;
    }

    // Nun sollten wir eine PT haben mit welcher wir arbeiten können
    pt[pt_idx] = (phys_addr & ~0xFFFULL) | flags;
}

extern char _kstartaddr[];  // Kernel start nach Linker Script
//extern char _ktextaddr[];
extern char _krodataaddr[];
extern char _kdataaddr[];
extern char _kbssaddr[];
extern char _kendaddr[];    // Kernel end nach Linker Script

/** @attention Diese Funktion ist kein Teil eines Headers, sie wird extern Referenziert 
 * @warning NUR FÜR DEN BSP KERN VERWENDEN! Bei SMP Kernen die arch_mempage_load Funktion verwenden*/
void mempage_init(void){
    // Okay, diese Funktion wird lustig...
    // Wir erstellen eine komplett neue PML4 Tabelle basierend auf den Linker Script und der Boot Memory Map
    // Die Limine PML4 Tabelle sollte nicht weiterverwendet werden um abhängigkeiten zu vermeiden

    // Zuerst eine PML4 Tabelle anlegen
    mempml4s[0] = OBJ(P2V(pgalloc(sizeof(uint64_t) * 512)), uint64_t);
    memset(mempml4s[0], 0, sizeof(uint64_t) * 512);

    // Dann die HHDM eintragen, damit wir die HHDM nutzen können
    // Hier wird festes 1GB Mapping genutzt
    uintptr_t hhdm_curr = MEMPAGE_HHDM_BASE;
    uintptr_t hhdm_end  = MEMPAGE_HHDM_BASE + hw_info.hhdm_size;
    uintptr_t phys_addr = hhdm_curr - MEMPAGE_HHDM_BASE;

    while (hhdm_curr < hhdm_end) {
        mempage_m1g(hhdm_curr, phys_addr, MEMPAGE_P | MEMPAGE_RW, 0);
        hhdm_curr += 0x40000000; // 1GB
        phys_addr += 0x40000000; // 1GB
    }

    // Dann die MMIO Map eintragen, damit wir die MMIO nutzen können
    uintptr_t mmio_curr = MEMPAGE_MMIO_BASE;
    uintptr_t mmio_end  = MEMPAGE_MMIO_BASE + hw_info.hhdm_size;
    uintptr_t mmio_phys = mmio_curr - MEMPAGE_MMIO_BASE;
    while (mmio_curr < mmio_end) {
        mempage_m1g(mmio_curr, mmio_phys, MEMPAGE_P | MEMPAGE_RW | (1 << 4) | (1 << 3), 0);
        mmio_curr += 0x40000000; // 1GB
        mmio_phys += 0x40000000; // 1GB
    }

    // Jetzt sollten die MMIO und HHDM Bereiche gemappt sein (also hoffentlich ohne Fehler)
    // Jetzt müssen die Kernel Bereiche gemappt werden, damit wir den Kernel nutzen können
    // Das wird ein sehr komplizierter Prozess, da wir hier nicht sturr 1GB Pages nutzen können, 
    // da der Kernel in wirklichkeit nicht 1GB aligned ist und seine Segmente nicht 1GB aligned sind. Also müssen wir hier 2MB Pages nutzen, 
    // was bedeutet, dass wir die PDs erstellen müssen und die PTs erstellen müssen.
    // ._.

    // Fange an in der Wir die Kernel größe an sich ermitteln
    uintptr_t kstart  = ADDR(_kstartaddr);      // FLAGS: RW  | PRESENT
    uintptr_t kend    = ADDR(_kendaddr);        // (ENDE SOLLTE NICHT GEMAPT WERDEN)
    //uintptr_t ktext   = ADDR(_ktextaddr);       // FLAGS: RWX | PRESENT
    uintptr_t krodata = ADDR(_krodataaddr);     // FLAGS: R   | PRESENT
    uintptr_t kdata   = ADDR(_kdataaddr);       // FLAGS: RWX | PRESENT
    uintptr_t kbss    = ADDR(_kbssaddr);        // FLAGS: RW  | PRESENT
    // Das sind alle Segmente des Kernels die gemappt werden müssen

    uintptr_t kcurr = ALIGN_DOWN(kstart, (2 * 1024 * 1024));    // Um direkt mit 2MB Pages anfangen zu können
    
    struct limine_kernel_address_response* kares = OBJ(kernel_address_request.response, struct limine_kernel_address_response);
    if (unlikely(kares == NULL)) kpanic("Apparently this Kernel doesnt exists according to Limine... Yeah, check your setup and send your complaints to them not me!");
    uintptr_t kphys = kares->physical_base;
    if (unlikely(kphys == 0ULL)) kpanic("Apparently this Kernel does exists according to Limine but its at address 0... Yeah, check your setup and send your complaints to them not me!");

    // TEXT
    while (kcurr < krodata){
        bool aligned_1g = ((kcurr & (PAGE_1G - 1)) == 0) && ((kphys & (PAGE_1G - 1)) == 0);
        bool aligned_2m = ((kcurr & (PAGE_2M - 1)) == 0) && ((kphys & (PAGE_2M - 1)) == 0);
         if (unlikely(((kcurr + (1024 * 1024 * 1024) ) < krodata) && aligned_1g)){
            // 1GB Mapping
            mempage_m1g(kcurr, kphys, MEMPAGE_RW | MEMPAGE_P , 0);
            kcurr += (1024 * 1024 * 1024);
            kphys += (1024 * 1024 * 1024);
        } else if (likely(((kcurr + (2 * 1024 * 1024) ) < krodata) && aligned_2m)){
            // 2MB Mapping
            mempage_m2m(kcurr, kphys, MEMPAGE_RW | MEMPAGE_P, 0);
            kcurr += (2 * 1024 * 1024);
            kphys += (2 * 1024 * 1024);
        } else {
            // 4KB Mapping
            mempage_m4k(kcurr, kphys, MEMPAGE_RW | MEMPAGE_P, 0);
            kcurr += 0x1000;
            kphys += 0x1000;
        }
    }


    // RODATA
    while (kcurr < kdata){
        bool aligned_1g = ((kcurr & (PAGE_1G - 1)) == 0) && ((kphys & (PAGE_1G - 1)) == 0);
        bool aligned_2m = ((kcurr & (PAGE_2M - 1)) == 0) && ((kphys & (PAGE_2M - 1)) == 0);
         if (unlikely(((kcurr + (1024 * 1024 * 1024) ) < kbss) && aligned_1g)){
            // 1GB Mapping
            mempage_m1g(kcurr, kphys, MEMPAGE_P | MEMPAGE_NX, 0);
            kcurr += (1024 * 1024 * 1024);
            kphys += (1024 * 1024 * 1024);
        } else if (likely(((kcurr + (2 * 1024 * 1024) ) < kbss) && aligned_2m)){
            // 2MB Mapping
            mempage_m2m(kcurr, kphys, MEMPAGE_P | MEMPAGE_NX, 0);
            kcurr += (2 * 1024 * 1024);
            kphys += (2 * 1024 * 1024);
        } else {
            // 4KB Mapping
            mempage_m4k(kcurr, kphys, MEMPAGE_P | MEMPAGE_NX, 0);
            kcurr += 0x1000;
            kphys += 0x1000;
        }
    }

    // BSS
    while (kcurr < kend){
        bool aligned_1g = ((kcurr & (PAGE_1G - 1)) == 0) && ((kphys & (PAGE_1G - 1)) == 0);
        bool aligned_2m = ((kcurr & (PAGE_2M - 1)) == 0) && ((kphys & (PAGE_2M - 1)) == 0);
         if (unlikely(((kcurr + (1024 * 1024 * 1024) ) < kend) && aligned_1g)){
            // 1GB Mapping
            mempage_m1g(kcurr, kphys, MEMPAGE_RW | MEMPAGE_P | MEMPAGE_NX, 0);
            kcurr += (1024 * 1024 * 1024);
            kphys += (1024 * 1024 * 1024);
        } else if (likely(((kcurr + (2 * 1024 * 1024) ) < kend) && aligned_2m)){
            // 2MB Mapping
            mempage_m2m(kcurr, kphys, MEMPAGE_RW | MEMPAGE_P | MEMPAGE_NX, 0);
            kcurr += (2 * 1024 * 1024);
            kphys += (2 * 1024 * 1024);
        } else {
            // 4KB Mapping
            mempage_m4k(kcurr, kphys, MEMPAGE_RW | MEMPAGE_P | MEMPAGE_NX, 0);
            kcurr += 0x1000;
            kphys += 0x1000;
        }
    }

    load_cr3(ADDR(V2P(mempml4s[0])));
    //mempage_m1g(0x1000, 0x1000, MEMPAGE_P, 0);
}

void mempage_map(uintptr_t virt_addr, uintptr_t phys_addr, size_t length, uint64_t flags, uint32_t cid){
    uintptr_t vcurr = virt_addr;
    uintptr_t pcurr = phys_addr;
    uintptr_t vend = virt_addr + length;
    while (vcurr < vend){
        bool aligned_1g = ((vcurr & (PAGE_1G - 1)) == 0) && ((pcurr & (PAGE_1G - 1)) == 0);
        bool aligned_2m = ((vcurr & (PAGE_2M - 1)) == 0) && ((pcurr & (PAGE_2M - 1)) == 0);
         if (unlikely(((vcurr + (1024 * 1024 * 1024) ) < vend) && aligned_1g)){
            // 1GB Mapping
            mempage_m1g(vcurr, pcurr, flags, cid);
            vcurr += (1024 * 1024 * 1024);
            pcurr += (1024 * 1024 * 1024);
        } else if (likely(((vcurr + (2 * 1024 * 1024) ) < vend) && aligned_2m)){
            // 2MB Mapping
            mempage_m2m(vcurr, pcurr, flags, cid);
            vcurr += (2 * 1024 * 1024);
            pcurr += (2 * 1024 * 1024);
        } else {
            // 4KB Mapping
            mempage_m4k(vcurr, pcurr, flags, cid);
            vcurr += 0x1000;
            pcurr += 0x1000;
        }
    }
}

bool mempage_is_mapped(uintptr_t virt_addr, uint32_t cid){
    // Hier prüfen wir ob ein Bereich gemappt ist
    // Diese Funktion sollte möglichst schnell sein
    uint64_t* pml4 = mempml4s[cid];
    if (unlikely(pml4 == NULL)) return false;
    uint64_t pml_e = pml4[PML4_IDX(virt_addr)];
    if (unlikely(!(pml_e & MEMPAGE_P))) return false;
    uint64_t* pdpt = OBJ(P2V(pml_e & ~0xFFFULL), uint64_t);
    uint64_t pdpt_e= pdpt[PDPT_IDX(virt_addr)];
    if (unlikely(!(pdpt_e & MEMPAGE_P))) return false;
    if (likely(pdpt_e & MEMPAGE_PS)) return true;
    uint64_t* pd = OBJ(P2V(pdpt_e & ~0xFFFULL), uint64_t);
    uint64_t pd_e= pd[PD_IDX(virt_addr)];
    if (unlikely(!(pd_e & MEMPAGE_P))) return false;
    if (likely(pd_e & MEMPAGE_PS)) return true;
    uint64_t* pt = OBJ(P2V(pd_e & ~0xFFFULL), uint64_t);
    uint64_t pt_e= pt[PT_IDX(virt_addr)];
    return pt_e & MEMPAGE_P;
}

static inline bool mempage_table_empty(uint64_t *table){
    for (uint32_t i = 0; i < 512; i++) {
        if (unlikely(table[i] & MEMPAGE_P))
            return false;
    }

    return true;
}



void mempage_unmap(uintptr_t virt_addr, size_t length, uint32_t cid){
    // Hier soll ein gemapter bereich befreit werden
    // Dafür muss durch jede einzelne Tabelle gelaufen werden und diese Freigegeben werden
    uint64_t* pml4 = mempml4s[cid];
    if (unlikely(pml4 == VNULL || pml4 == NULL)) return;
    
    // Rufe die PDPT ab für den Start
    uintptr_t curr = virt_addr;
    uintptr_t end = virt_addr + length;
    while (curr < end){
        uint64_t pml_e = pml4[PML4_IDX(curr)];
        if (unlikely(!(pml_e & MEMPAGE_P))) return;
        uint64_t* pdpt = OBJ(P2V(pml_e & ~0xFFFULL), uint64_t);
        uint64_t pdpt_e= pdpt[PDPT_IDX(curr)];
        if (unlikely(!(pdpt_e & MEMPAGE_P))) {curr += 0x40000000; continue;}
        if (unlikely((pdpt_e & MEMPAGE_PS))) {
            pdpt[PDPT_IDX(curr)] = 0;
            if (unlikely(mempage_table_empty(pdpt))){
                pml4[PML4_IDX(curr)] = 0;
                pgfree(OBJ(V2P(pdpt), void));
            }
            curr += (1024*1024*1024);
            continue;
        }
        
        // PD befreien
        uint64_t* pd = OBJ(P2V(pdpt_e & ~0xFFFULL), uint64_t);
        uint64_t pd_e= pd[PD_IDX(curr)];
        if (unlikely(!(pd_e & MEMPAGE_P))) {curr += 0x200000; continue;}
        if (likely((pd_e & MEMPAGE_PS))) {
            pd[PD_IDX(curr)] = 0;
            if (unlikely(mempage_table_empty(pd))){ 
                pdpt[PDPT_IDX(curr)] = 0;
                pgfree(OBJ(V2P(pd), void));
            } 
            curr += (2*1024*1024);
            continue;
        }

        // PT befreien
        uint64_t* pt = OBJ(P2V(pd_e & ~0xFFFULL), uint64_t);
        uint64_t pt_e= pt[PT_IDX(curr)];
        if (unlikely(!(pt_e & MEMPAGE_P))) {curr += 4096; continue;}
        pt[PT_IDX(curr)] = 0;
        if (unlikely(mempage_table_empty(pt))) {
            pd[PD_IDX(curr)] = 0;
            pgfree(OBJ(V2P(pt), void));
        }
        curr += 4096;
    }
}

/* Zum erstellen einer Kern spezifischen PML4 */
void mempage_load(uint32_t core_id) {
    if (unlikely(core_id >= MAX_CORES)) kpanic("Core ID exceeds maximum cores supported by the kernel! You should use the virtual core ID instead of the physical core ID for this function.");
    if (unlikely(mempml4s[core_id] == NULL)) {
        mempml4s[core_id] = OBJ(P2V(pgalloc(sizeof(uint64_t) * 512)), uint64_t);
        memset(mempml4s[core_id], 0, sizeof(uint64_t) * 512);
        copy_limine(mempml4s[core_id], mempml4s[0]); // Kopiere die PML4 des BSP Kerns in den neuen Kern
    }
    // Diese Funktion kann für jede aktualisierung der PML4 aufgerufen werden,
    // sollte sie aber nicht, weil jedes mal ein unötiger Check passiert.
    // Für den solchen Fall steht mempage_reload zur Verfügung welche die PML4 einfach nur neu lädt.
    load_cr3(V2P(mempml4s[core_id]));
}

void mempage_reload(uint32_t core_id) {
    if (unlikely(core_id >= MAX_CORES)) kpanic("Core ID exceeds maximum cores supported by the kernel! You should use the virtual core ID instead of the physical core ID for this function.");
    if (unlikely(mempml4s[core_id] == NULL)) kpanic("PML4 for this core is not initialized! Call mempage_load first.");
    load_cr3(V2P(mempml4s[core_id]));
}

void mempage_lock(uintptr_t start, size_t length) {
    if (unlikely(length == 0))
        return;

    start = ALIGN_DOWN(start, PAGE_SIZE);

    uint64_t pages = (length + PAGE_SIZE - 1) / PAGE_SIZE;
    uint64_t spage = PHYS_TO_PAGE(start);

    // Hier prüfen, dass spage und pages innerhalb
    // der tatsächlichen page_array-Kapazität liegen.

    hw_info.page_array[spage] = (pages << 1) | 1ULL;

    for (uint64_t i = 1; i < pages; i++) {
        hw_info.page_array[spage + i] = 1ULL;
    }
}

void mempage_unlock(uintptr_t start) {
    start = ALIGN_DOWN(start, PAGE_SIZE);

    uint64_t spage = PHYS_TO_PAGE(start);
    uint64_t page_e = hw_info.page_array[spage];

    if (unlikely(!(page_e & 1ULL)))
        return;

    hw_info.page_array[spage] = 0ULL;
    uint64_t pages = page_e >> 1;

    if (unlikely(pages == 0))
        return;

    for (uint64_t i = 1; i < pages; i++) {
        hw_info.page_array[spage + i] = 0ULL;
    }
}

attr(unused)
void mempage_unlock_area(uintptr_t start, size_t length){
    start = ALIGN_DOWN(start, PAGE_SIZE);

    uint64_t spage = PHYS_TO_PAGE(start);
    uint64_t page_e = hw_info.page_array[spage];

    if (unlikely(!(page_e & 1ULL)))
        return;

    uint64_t pages = (length + PAGE_SIZE - 1) / PAGE_SIZE;

    if (unlikely(pages == 0))
        return;

    for (uint64_t i = 0; i < pages; i++) {
        hw_info.page_array[spage + i] = 0ULL;
    }
}

bool mempage_test_lock(uintptr_t addr){
    // 1. Adresse Nach unten ausrichten
    // 2. Prüfen ob Bit 0 im Page eintrag gesetzt ist
    addr = ALIGN_DOWN(addr, PAGE_SIZE);
    return (hw_info.page_array[PHYS_TO_PAGE(addr)] & 1ULL);
}

uint64_t mempage_get_lock_size(uintptr_t addr){
    addr = ALIGN_DOWN(addr, PAGE_SIZE);
    uint64_t entry = hw_info.page_array[PHYS_TO_PAGE(addr)];
    if (unlikely(!(entry & 1ULL))) return 0ULL;
    return entry >> 1;
}