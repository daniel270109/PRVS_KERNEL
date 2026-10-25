#include <std/defs.h>
#include <std/stdlib.h>
#include <kernel/boot/limine.h>
#include <arch/amd64/kernel/device/hw_info.h>
#include <arch/amd64/kernel/std.h>
#include <arch/amd64/kernel/debug/serial.h>
#include <stddef.h>
#include <stdint.h>
#include <arch/amd64/kernel/memman/allocs/pgalloc.h>
#include <arch/amd64/kernel/memman/map/mempage.h>
#include <arch/amd64/kernel/crypto/rand/random.h>
#include <arch/amd64/kernel/memman/allocs/challoc.h>
#include <arch/amd64/kernel/memman/allocs/gtalloc.h>
#include <arch/amd64/hal/cpu/cpu.h>
#include <arch/amd64/drivers/interrupt/lapic.h>

/*
 Kernel INIT für AMD64
 Einstieg in den AMD64 Kernel
 31.08.26 */

// _kinit
void _kinit(uint32_t vcid);

 /** @attention Diese Funktion ist kein Teil eines Headers, sie wird extern Referenziert 
 * @warning NUR FÜR DEN BSP KERN VERWENDEN! Bei SMP Kernen die arch_mempage_load Funktion verwenden*/
extern void mempage_init(void);

/** @brief Lädt die GDT und TSS */
extern void gdt_tss_load(uint32_t vcid);

/**
 * @brief INIT funktion der IDT 
 * @warning Kein Teil des Headers, somit nur mit extern verwendbar*/
extern void idt_load();

/**
 * @brief Initialisiert den LAPIC
 * @warning Kein Teil eines Headers */
extern void __lapic_init();

/**
 * @brief Externe SMBIOS Entry Adresse zum angeben */
extern uintptr_t smbios_entry_addr;

/** 
 * @brief Extern referenzierte INIT Funktion für den Stack 
 * @note Setzt den Stack und speichert ihn unter "Assigned" in der GS Base 
 * @param vcid Die Virtuelle Kern ID für welchen der Stack gesetzt werden soll
 * @warning Nur vor dem Thread INIT ausführen und NIEMALS DOPPELT AUSFÜHREN! SPRINGT AUF _KINIT*/
void _stack_init(uint32_t vcid);

/* --- LIMINE REQUESTS --- 
 * Wichtig für Fehlerausgabe und Memory Map 
 */
static volatile struct limine_framebuffer_request   framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};
static volatile struct limine_memmap_request        memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0
};
static volatile struct limine_rsdp_request          rsdp_request = {
    .id = LIMINE_RSDP_REQUEST,
    .revision = 0
};
static volatile struct limine_boot_time_request     bt_req = {
    .id = LIMINE_BOOT_TIME_REQUEST,
    .revision = 0
};
static volatile struct limine_smbios_request        smbios_req = {
    .id = LIMINE_SMBIOS_REQUEST,
    .revision = 0
};
//static volatile struct limine_hhdm_request hhdm_request = {
//    .id = LIMINE_HHDM_REQUEST,
//    .revision = 0
//};

/* RESOURCEN */

kcpu_lcl_t cpu_lcl_data[MAX_CORES];
hw_info_t  hw_info = {0};

/* KERNEL */

static uintptr_t parse_bootmemmap(){
    size_t rtotal = 0, rusable = 0, l_blck_size = 0, hhdm_size = 0;
    uintptr_t fub = UINTPTR_MAX; // first usable block
    struct limine_memmap_entry* l_blck = NULL; // größter USABLE Blocks
    struct limine_memmap_response* mres = memmap_request.response;
    if (unlikely(mres == NULL)) kpanic("Boot Memory Map not available! This is a bug in Limine. Send your complaints to the Limine developers!");
    //b.memmap.count = mres->entry_count;
    for (uint64_t idx = 0; idx < mres->entry_count; idx++){
        struct limine_memmap_entry* e = mres->entries[idx];

        // SERIAL DEBUG
        //serial_printf("-----[MEMMAP ENTRY NO. %d]-----\n", idx);
        //serial_printf("START ADDR: %p\n", e->base);
        //serial_printf("SIZE: %p\n", e->length);
        //serial_printf("TYPE: %p\n", e->type);
        //serial_printf("-----[MEMMAP ENTRY END]-----\n");


        uintptr_t end = e->base + e->length;
        if (end > hhdm_size) hhdm_size = end;
        rtotal += e->length;

        if (likely(e->type == LIMINE_MEMMAP_USABLE)) {
            if (unlikely(fub == UINTPTR_MAX)) fub = e->base;
            rusable += e->length;
            if (unlikely(e->length > l_blck_size)){
                l_blck_size = e->length;
                l_blck = e;
            }
        }
        
    }

    if (unlikely(l_blck_size == 0 || l_blck == NULL || fub == UINTPTR_MAX)) kpanic("No usable memory found in boot memory map! Tf is wrong with your system?");

    // Größe anhand des RAMs bestimmen
    size_t mpages = (hhdm_size + PAGE_SIZE - 1) / PAGE_SIZE;
    size_t needed = mpages * 8;     // Gebrauchte größe in Bytes
    
    if (unlikely(l_blck_size < needed)) kpanic("Not enough usable memory for page array! UEFI is likely broken or your system is too small for this kernel.");
    
    hw_info.total_ram = rtotal;
    hw_info.usable_ram = rusable;
    hw_info.page_array = OBJ(P2V(l_blck->base), uint64_t);
    hw_info.hhdm_size = hhdm_size;
    
    for(size_t idx = 0; idx < mpages; idx++){
        hw_info.page_array[idx] = 1ULL;
    }

    // EDIT 08.10.26
    // Statt jetzt die Bereich hier einfach zu sperren werden
    // Bereiche explizit freigegeben
    // Somit werden lücken in der MEMMAP umgangen

    uint64_t array_start_page = PHYS_TO_PAGE(l_blck->base);
    uint64_t array_pages      = (needed + PAGE_SIZE - 1) / PAGE_SIZE;

    l_blck->base += needed;
    l_blck->length -= needed;

    // Virtuelle Memmap aufbauen
    for (uint64_t idx = 0; idx < mres->entry_count; idx++){
        struct limine_memmap_entry* e = mres->entries[idx];
        // Alter Code der Sperren würde
        /*if (unlikely(e->type == LIMINE_MEMMAP_USABLE)) continue;
        uint64_t bytes = e->length;
        uint64_t pages = (bytes + PAGE_SIZE - 1) / PAGE_SIZE;
        hw_info.page_array[PHYS_TO_PAGE(e->base)] = (pages << 1 | 1ULL);*/

        // EDIT von 08.10.26
        if (likely(e->type != LIMINE_MEMMAP_USABLE)) goto lock; // Skippe diesen Bereiche
        // Freien Bereich freigeben
        uint64_t n_tunl = e->length / PAGE_SIZE;
        for (uint64_t pidx = 0; pidx < n_tunl; pidx++){
            mempage_unlock(e->base + (pidx * PAGE_SIZE));
        }

        continue;

        lock: {
            // EDIT 11.10.26 13:57 
            // Extra bereiche Sperren welche nicht usable sind wegen Performance für PGALLOC
            mempage_lock(e->base, e->length);
        }
    }

    // Das Array sperrt sich selbst an seiner eigenen Start-Page:
    hw_info.page_array[array_start_page] = (array_pages << 1) | 1ULL;

    return fub;
}

// Reserviert Bootcode Basis
static inline void setup_bootcode_base(){
    uintptr_t boot_code_base = ADDR(pgalloc(PAGE_SIZE));
    if (unlikely(boot_code_base == UINTPTR_MAX)) kpanic("Failed to allocate memory for boot code base! This is likely a bug or theres something wrong with your system.");
    if (unlikely(boot_code_base > 0xFFFF)) kpanic("Boot code base is over the adressable Range! Most likely a bug in the bootloader. For more information, google \"Realmode X86\".");
    hw_info.boot_code_base = boot_code_base;
    memset((void*)boot_code_base, 0x00, PAGE_SIZE); // Boot Code sollte sauber sein, also auf 0x00 setzen
    
}

// Lädt die Lokalen Daten in GS
attr(no_stack_protector)
static inline void _kload_gs_cpu(uint32_t vcid){
    if (unlikely(vcid > MAX_CORES)) kpanic("Damn Tf how many cores do you have? Tf you running this on? Exceeded Core Max for this Build.");
    uint32_t eax, ebx, ecx, edx;
    kcpu_lcl_t* lcl = &cpu_lcl_data[vcid];
    
    // Versuch 1: Leaf 0x1F (Neuere CPUs / VMs)
    __asm__ __volatile__("cpuid" 
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) 
        : "a"(0x1F), "c"(0));

    if (edx != 0) goto success;

    // Fallback: Leaf 0x0B (Standard für x2APIC)
    __asm__ __volatile__("cpuid" 
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) 
        : "a"(0x0B), "c"(0));

success:

    lcl->pcid = edx;
    lcl->vcid = vcid;
    
    // Diese Variablen dürfen nur hier gesetzt werden
    // und sollten dannach nicht mehr verändert werden
    // Sie sind kritisch für Erkennung und Mapping

    // Nun zu dem Canary welcher ebenfalls hier gesetzt wird
    lcl->canary = getrandom64f(vcid);

    // Nun die Daten in GS laden
    uint64_t data = (uint64_t) ADDR(lcl);
    uint32_t low = (uint32_t)((uintptr_t)data);
    uint32_t high = (uint32_t)(((uintptr_t)data) >> 32);
    asm volatile("wrmsr" :: "c"(0xC0000101), "a"(low), "d"(high));
}

// Prüft alle CPU Features (ein Fault hier ist direkt kpanic)
attr(no_stack_protector)
static inline void chk_features(uint32_t vcid){
    uint32_t eax, ebx, ecx, edx;
    cpuid(0x80000001, 0, &eax, &ebx, &ecx, &edx);

    if (unlikely((edx & (1 << 26)) == 0)) kpanic("No Huge page support! This is needed for the Kernel!");
    if (unlikely((edx & (1 << 11)) == 0)) kpanic("No SYSCALL (which is bad). Kernel not able to run!");
    if (unlikely((edx & (1 << 20)) == 0)) kpanic("No XD Bit support. Please upgrade your CPU or throw away your PC, since its not Safe!");

    

    cpuid(0x07, 0, &eax, &ebx, &ecx, &edx);
    if (unlikely((ebx & (1 << 18)))) rand_set_rdseed(vcid, true);
    else rand_set_rdseed(vcid, false);
}

// Statischer Reload des GS Registers für den INIT
static inline void _kreload_gs(uint32_t vcid){
    kcpu_lcl_t* lcl = &cpu_lcl_data[vcid];
    uint64_t data = (uint64_t) ADDR(lcl);
    uint32_t low = (uint32_t)((uintptr_t)data);
    uint32_t high = (uint32_t)(((uintptr_t)data) >> 32);
    asm volatile("wrmsr" :: "c"(0xC0000101), "a"(low), "d"(high));
}

// Parst die Boot Time
static inline void parse_boottime(){
    if (unlikely(bt_req.response == NULL)) return;
    hw_info.boot_time = bt_req.response->boot_time;
}

// Parst die RSDP Request
static inline void parse_rsdpreq(){
    if (unlikely(rsdp_request.response == NULL)) {hw_info.rsdp_base = 0ULL; return;}
    hw_info.rsdp_base = V2P(ADDR(rsdp_request.response->address));
}

// Parst die Framebuffer Request
static inline void parse_framebuffer(){
    struct limine_framebuffer_response* fres = framebuffer_request.response;
    if (unlikely(fres == NULL)) return; // Das kann passieren

    // Wenn der Code hier ist gibt es Framebuffer
    // Anfangen die Anzahl an Framebuffern zu kopieren
    hw_info.fb_info.fb_count = fres->framebuffer_count;

    // Framebuffer Array allozieren
    struct hw_framebuffer** fba = challoc((fres->framebuffer_count * sizeof(uintptr_t)));
    if (unlikely(fba == NULL)) kpanic("Framebuffer allocation failed");
    hw_info.fb_info.fb = fba;

    // Nun durch jedes Framebuffer gehen
    uint64_t nfres = 0;
    for (uint64_t idx = 0; idx < hw_info.fb_info.fb_count; idx++){
        struct limine_framebuffer* lfb = fres->framebuffers[idx];                    // Das Limine Framebuffer
        struct hw_framebuffer* fb = challoc(sizeof(struct hw_framebuffer));     // Unser Framebuffer welches über challoc alloziert wird
        
        if (unlikely(fb == NULL || lfb->address == NULL)) {
            // Hier hat leider eine allokation nicht funktioniert oder das Framebuffer ist defekt
            // Wir veringern den Framebuffer count und überspringen ihn
            hw_info.fb_info.fb_count--;
            continue;
        }

        // Framebuffer Infos kopieren
        fb->address = OBJ(V2M(lfb->address), void);

        if (unlikely(lfb->edid != NULL && lfb->edid_size > 0)) fb->edid = OBJ(V2M(lfb->edid), void);
        else fb->edid = NULL;

        fb->height = lfb->height;
        fb->width  = lfb->width;

        fb->mode_count = lfb->mode_count;
        size_t needed = sizeof(struct hw_video_mode) * fb->mode_count;
        if (likely(fb->mode_count != 0)) {
            // Platz für die Video Mode array machen
            struct hw_video_mode* modes = gtalloc(needed, GTALLOC_ID_STATIC_USE);
            if (unlikely(modes == NULL)) kpanic("Something has gone very wrong in this kernel. Framebuffer mode alloc via challoc failed");
            fb->modes = modes;
        }

        fb->pitch               = lfb->pitch;
        fb->edid_size           = lfb->edid_size;
        fb->bpp                 = lfb->bpp;
        fb->memory_model        = lfb->memory_model;
        fb->red_mask_size       = lfb->red_mask_size;
        fb->red_mask_shift      = lfb->red_mask_shift;
        fb->blue_mask_size      = lfb->blue_mask_size;
        fb->blue_mask_shift     = lfb->blue_mask_shift;
        fb->green_mask_size     = lfb->green_mask_size;
        fb->green_mask_shift    = lfb->green_mask_shift;

        // Basic Infos kopiert
        // Nun die Video Modes kopieren
        uint64_t _temp_vm_n = fb->mode_count;
        uint64_t _temp_vm_c = 0;
        for (uint64_t vidx = 0; vidx < fb->mode_count; vidx++){
            struct limine_video_mode* vm = lfb->modes[vidx];
            if (unlikely(vm == NULL)) {
                // Dieser zähler zählt in diesen fall runter
                // Am ende des Codes wird geprüft ob er 0 ist
                // Wenn er 0 sein sollte waren keine gültigen Video Modes vorhanden
                // und die Array wird wieder freigegeben
                _temp_vm_n--;
                continue;

            }
            
            struct hw_video_mode* hvm = &fb->modes[_temp_vm_c++];

            // Wenn hier dann handelt es sich um einen gültigen Video Mode
            hvm->height = vm->height;
            hvm->width  = vm->width;
            hvm->pitch  = vm->pitch;
            hvm->bpp    = vm->bpp;

            hvm->memory_model       = vm->memory_model;
            hvm->red_mask_size      = vm->red_mask_size;
            hvm->red_mask_shift     = vm->red_mask_shift;
            hvm->blue_mask_size     = vm->blue_mask_size;
            hvm->blue_mask_shift    = vm->blue_mask_shift;
            hvm->green_mask_size    = vm->green_mask_size;
            hvm->green_mask_shift   = vm->green_mask_shift;
        }

        // After Check für die Video Modes
        // Wenn _temp_vm_n == 0 ist dann kann die Array wieder freigegeben werden
        if (unlikely(_temp_vm_n == 0)){
            // Array freigeben
            gtfree(fb->modes, needed, GTALLOC_ID_STATIC_USE);
            fb->modes = NULL;
            fb->mode_count = 0;
        }

        // Nun kommt der letze Schritt
        // EDID und Framebuffer müssen via mempage gesperrt werden
        size_t fb_size = fb->pitch * fb->height;
        mempage_lock(M2P(fb->address), fb_size);
        
        // Und (wenn vohanden) EDID Sperren
        if (unlikely(fb->edid_size != 0)) mempage_lock(M2P(fb->edid), fb->edid_size);

        //serial_write("---Framebuffer---\n");
        //serial_printf("ADDR: %p | SIZE: %p | EDID: %p | EDID SIZE: %p\n", fb->address, fb_size, fb->edid, fb->edid_size);
        //serial_printf("RMS: %p | RMSHFT: %p\nBMS: %p | BMSHFT: %p\nGMS: %p | GMSHFT: %p\n", fb->red_mask_size, fb->red_mask_shift, fb->blue_mask_size, fb->blue_mask_shift, fb->green_mask_size, fb->green_mask_shift);
        //serial_printf("PITCH: %p | WIDTH: %p | HEIGHT: %p | BPP: %p\n", fb->pitch, fb->width, fb->height, fb->bpp);
        //serial_printf("MODE COUNT: %p | MODE ADDR: %p | MEM MODEL: %p\n", fb->mode_count, fb->modes, fb->memory_model);
        //serial_printf("TEST : %p", mread32(ADDR(fb->address)));
        hw_info.fb_info.fb[nfres++] = fb;
    }
}

// Parst SMBIOS Request
static inline void parse_smbios(){
    struct limine_smbios_response* sres = smbios_req.response;
    if (unlikely(sres == NULL)) return;
    
    if (likely(sres->entry_64 != NULL)) smbios_entry_addr = ADDR(sres->entry_64);
    else smbios_entry_addr = ADDR(sres->entry_32);
}

// Aktiviert NX 
static void enable_nx(void){
    uint64_t msr = 0;
    asm volatile("rdmsr" : "=A"(msr) : "c"(0xC0000080));
    msr |= (1ULL << 11);
    asm volatile("wrmsr" :: "c"(0xC0000080), "A"(msr));
}

/* --- KERNEL INIT --- */

// Einstieg in den Kernel (für BSP Kern)
attr(no_stack_protector)
void _kearly_init(void){
    serial_init();
    /* ****Memory Laden****
     * Die Reihenfolge hier ist kritisch und sollte nicht verändert werden */
     // HIER KEIN STACK PROTECTOR VERWENDEN
    chk_features(0);    // Wichtig um nicht unterstüzte Prozessoren zu erkennen und RDSEED support einzustufen
    _kload_gs_cpu(0);   // Wichtig um die CPU lokalen Daten zu laden
    enable_nx();             // NX aktivieren, da wir es brauchen werden
    // AB HIER DÜRFEN STANDARD KERNEL FUNKTIONEN VERWENDET WERDEN
    // Der canary wurde durch GS geladen und ist einsatzbereit, im bestenfalle direkt durch rdseed erstellt
    uintptr_t first_usable_block = parse_bootmemmap();  // Brauchen wir um die Page Array zu initialisieren und die Memory Map zu erstellen
    if (unlikely(first_usable_block == UINTPTR_MAX)) kpanic("There is no usable memory acording to the boot memory map! This is a bug in Limine or your bootloader. Good Luck fixing this.");
    _pgalloc_set_bump_start(first_usable_block);    // Das hier startet den Bump Allocator an der ersten freien Page, die wir in der Boot Memory Map gefunden haben
    setup_bootcode_base(); // Boot Code Base aufbauen, damit SMP funktioniert
    mempage_init(); // Paging initialisieren, damit wir die HHDM und MMIO nutzen können
    parse_boottime();
    parse_rsdpreq();

    // Challoc (erster Cache Allokator) einrichten
    if (unlikely(!_gtalloc_set_start_addr(ADDR(P2V(pgalloc(8388608))), 8388608))) kpanic("GTALLOC START FAILED. Get this fixed");
    if (unlikely(!_challoc_set_addr(ADDR(P2V(pgalloc(8388608)))))) kpanic("Challoc failed to set. Its not good");

    // Ab hier kann der Code mit eigenen Mapping laufen
    
    // Framebuffer Parsen
    parse_framebuffer();

    // SMBIOS Parsen
    parse_smbios();

    // ==============
    //   BASIC INIT FERTIG
    // ==============

    // Nun muss in _kinit gesprungen werden
    // Das passiert über _stack_init
    _stack_init(0);
    //_kinit(0);
    kpanic("_kinit return! This is a serious Fault in the main Kernel structure!");
    while(1) hlt();
}

// ============
// Kernel INIT
// ============

// Kernel wird hier initialisiert
attr(noinline, noreturn)
void _kinit(uint32_t vcid){
    // Es kann unter umständen passieren dass GS nun 0 ist, da wir den Stack gewechselt haben
    // Daher müssen wir GS neu laden, da wir die CPU lokalen Daten brauchen
    // Wichtig: Hier muss keine komplette _kload_gs_cpu Funktion ausgeführt werden, da wir die CPU lokalen Daten bereits geladen haben
    // Sie müssen einfach nur wieder in GS geladen werden, da wir den Stack gewechselt haben
    
    _kreload_gs(vcid); // Das passiert hier
    // Nun können wir die CPU lokalen Daten über GS wieder verwenden für den Rest des Codes

    // Zuerst muss die GDT geladen werden
    // Diese ist zuerst eine Standard GDT welche vorher fest eingerichtet wurde
    // Dabei wird ebenfalls die TSS geladen, da sich es in einen Zug anbietet
    // Diese zwei Module sind sozusagen als ein Modul zu betrachten
    gdt_tss_load(vcid);

    // Nun kann die IDT geladen werden
    idt_load();

    // GDT sollte geladen sein
    // TSS sollte geladen sein
    // IDT sollte geladen sein

    // Treiber laden
    
    // Lapic initialisieren
    __lapic_init();

    // RSDP Interface laden
    extern bool rsdp_load_entry(uintptr_t phys_addr);
    if (unlikely(!rsdp_load_entry(hw_info.rsdp_base))) {
        kpanic("[ERROR] Loading of RSDP failed.\n");
    }

    kpanic("_kinit end reached. If you see this in a Final Version then theres something wrong.");
    unreachable();
}