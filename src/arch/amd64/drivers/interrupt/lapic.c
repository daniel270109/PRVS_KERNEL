/* LAPIC CODE */

#include <arch/amd64/kernel/std.h>
#include <arch/amd64/hal/cpu/cpu.h>
#include <arch/amd64/drivers/interrupt/lapic.h>
#include <stdint.h>

#define _L_DECISSION(func1, func2)  if(likely(cpu_get_feature_flags() & CPU_FEATURE_X2APIC)) func1(); \
                                    else func2();

/* ========== DEFS FÜR PUBLIC ========== */

/* EDIT/Erklärng
 * Das Feature Flag "X2APIC" ist ausdrücklich dafür gedacht um zu zeigen ob der Kern es aktiviert hat
 * Wenn er es nicht aktiviert hat wird es seinen Grund haben (evt. defekt) und somit auch nicht mehr aktivieren
 * Quasi ein Fail Safe im Falle wenn der x2APIC während Runtime kaputtgehen sollte */

typedef void(*lvoid_func)(void);    // Standard LAPIC Funktion
typedef uint8_t(*lerr_func_t)(void);
typedef void(*lipi_func)(uint32_t, uint32_t, uint8_t);
typedef uint32_t(*ltimer_ret_func)(void);
typedef void(*lset_func)(uint32_t);

static lvoid_func umask_timer;
static lvoid_func mask_timer;
static lvoid_func umask_thermal;
static lvoid_func mask_thermal;
static lvoid_func umask_perfcount;
static lvoid_func mask_perfcount;
static lvoid_func umask_error;
static lvoid_func mask_error;
static lvoid_func umask_lint0;
static lvoid_func mask_lint0;
static lvoid_func umask_lint1;
static lvoid_func mask_lint1;
static lvoid_func eoi;
static lipi_func  lipi;

static ltimer_ret_func ltimer_rdinital;
static ltimer_ret_func ltimer_rdcount;
static lset_func ltimer_setinitial;


/* ++++ LAPIC X2APIC CODE ++++ */

/** @brief Sendet einen EOI (End of Interrupt) Signal an den LAPIC */
attr(hot, always_inline)
static inline void x2apic_eoi() {
    _x2apic_write(0x80B, 0); // EOI Register
}

/** @brief Holt die ID des LAPIC */
attr(unused)
static inline uint32_t x2apic_get_id() {
    return (uint32_t)_x2apic_read(0x802); // ID Register
}

/** @brief Unmaskiert den Timer */
attr(unused)
static inline void x2apic_unmask_timer() {
    uint64_t v = _x2apic_read(0x832);
    v &= ~(1 << 16); // Bit 16 löschen -> Aktivieren
    _x2apic_write(0x832, v);
}

/** @brief Maskiert den Timer */
attr(unused)
static inline void x2apic_mask_timer() {
    uint64_t v = _x2apic_read(0x832);
    v |= (1 << 16); // Bit 16 setzen -> Deaktivieren
    _x2apic_write(0x832, v);
}

/** @brief Richtet den Timer Vektor ein */
attr(unused)
static inline void x2apic_setup_timer(uint8_t vector, uint8_t mode) {
    // Kombiniere Modus (Bits 17-18), Mask-Bit (hier aus) und Vector
    uint64_t config = (uint64_t)vector | ((uint64_t)mode << 17);
    _x2apic_write(0x832, config);
}

/** @brief Maskiert LINT0 */
attr(unused)
static inline void x2apic_mask_lint0() {
    uint64_t v = _x2apic_read(0x835);
    v |= (1 << 16); // Bit 16 setzen -> Deaktivieren
    _x2apic_write(0x835, v);
}

/** @brief Unmaskiert LINT0 */
attr(unused)
static inline void x2apic_unmask_lint0() {
    uint64_t v = _x2apic_read(0x835);
    v &= ~(1 << 16); // Bit 16 löschen -> Aktivieren
    _x2apic_write(0x835, v);
}

/** @brief Maskiert LINT1 */
attr(unused)
static inline void x2apic_mask_lint1() {
    uint64_t v = _x2apic_read(0x836);
    v |= (1 << 16); // Bit 16 setzen -> Deaktivieren
    _x2apic_write(0x836, v);
}

/** @brief Unmaskiert LINT1 */
attr(unused)
static inline void x2apic_unmask_lint1() {
    uint64_t v = _x2apic_read(0x836);
    v &= ~(1 << 16); // Bit 16 löschen -> Aktivieren
    _x2apic_write(0x836, v);
}

/** @brief Maskiert den x2APIC ERROR */
attr(unused)
static inline void x2apic_mask_error(){
    uint64_t ereg = _x2apic_read(0x837);
    ereg |= (1 << 16);
    _x2apic_write(0x837, ereg);
}

/** @brief Demaskiert den x2APIC ERROR */
attr(unused)
static inline void x2apic_unmask_error(){
    uint64_t ereg = _x2apic_read(0x837);
    ereg &= ~(1 << 16);
    _x2apic_write(0x837, ereg);
}

/** @brief Maskiert den x2APIC Performance Counter */
attr(unused)
static inline void x2apic_mask_perfcount(){
    uint64_t lreg = _x2apic_read(0x834);
    lreg |= (1 << 16);
    _x2apic_write(0x834, lreg);
}

/** @brief Demaskiert den x2APIC Performance Counter */
attr(unused)
static inline void x2apic_unmask_perfcount(){
    uint64_t lreg = _x2apic_read(0x834);
    lreg &= ~(1 << 16);
    _x2apic_write(0x834, lreg);
}

/** @brief Maskiert den xAPIC Thermal Sensor */
attr(unused)
static inline void x2apic_mask_thermal(){
    uint64_t lreg = _x2apic_read(0x833);
    lreg |= (1 << 16);
    _x2apic_write(0x833, lreg);
}

/** @brief Demaskiert den xAPIC Thermal Sensor */
attr(unused)
static inline void x2apic_unmask_thermal(){
    uint64_t lreg = _x2apic_read(0x833);
    lreg &= ~(1 << 16);
    _x2apic_write(0x833, lreg);
}

/** @brief Richtet den xAPIC ERROR ein */
attr(unused)
static inline void x2apic_setup_error(uint8_t vector){
    uint64_t config = (uint64_t)vector;
    _x2apic_write(0x837, config);
}

/** @brief Richtet den xAPIC Performance Counter ein */
attr(unused)
static inline void x2apic_setup_perfcount(uint8_t vector){
    uint64_t config = (uint64_t)vector;
    _x2apic_write(0x834, config);
}

/** @brief Richtet den xAPIC Thermal Sensor ein */
attr(unused)
static inline void x2apic_setup_thermal(uint8_t vector){
    uint64_t config = (uint64_t)vector;
    _x2apic_write(0x833, config);
}

/** @brief Liest das x2APIC Error Handling Register aus */
static inline uint8_t x2apic_readout_err(){
    return (uint8_t)(_x2apic_read(0x828));
}

/** @brief Löscht das ESR Register */
static inline void x2apic_clear_esr(){
    _x2apic_write(0x828, 0);
}

/** @brief Sendet einen IPI mit angegebenen Flags */
static inline void x2apic_send_ipi(uint32_t dest, uint32_t flags, uint8_t vector){
    uint64_t reg = ((uint64_t)(dest) << 32) | flags | vector;
    _x2apic_write(0x830, reg);
    pause();
}

/** @brief Liest das Initial Count Register aus */
static inline uint32_t x2apic_readout_initial(){
    return (uint32_t)_x2apic_read(0x838);
}

/** @brief Liest das Current Count Register aus */
static inline uint32_t x2apic_readout_count(){
    return (uint32_t)_x2apic_read(0x839);
}

/** @brief Setzt Initial Count */
static inline void x2apic_set_initial(uint32_t c){
    _x2apic_write(0x838, (uint64_t)c);
}

/* ++++ LAPIC XAPIC CODE ++++ */

#define LAPIC_BASE P2M(0xFEE00000)

/** @brief Sendet einen EOI */
attr(hot, always_inline)
static inline void xapic_eoi(){
    mwrite32(LAPIC_BASE + 0xB0, 0);
}

/** @brief Gibt die ID des LAPIC aus */
attr(unused)
static inline uint32_t xapic_get_id(){
    uint32_t vreg = mread32(LAPIC_BASE + 0x20);
    return ((vreg >> 24) & 0xFF);
}

/** @brief Maskiert den Timer */
attr(unused)
static inline void xapic_mask_timer(){
    uint32_t treg = mread32(LAPIC_BASE + 0x320);
    treg |= (1 << 16);
    mwrite32(LAPIC_BASE + 0x320, treg);
}

/** @brief Demaskiert den Timer */
attr(unused)
static inline void xapic_unmask_timer(){
    uint32_t treg = mread32(LAPIC_BASE + 0x320);
    treg &= ~(1 << 16);
    mwrite32(LAPIC_BASE + 0x320, treg);
}

/** @brief Richtet den xAPIC Timer ein */
attr(unused)
static inline void xapic_setup_timer(uint8_t vector, uint8_t mode){
    uint32_t config = (uint32_t)vector | ((uint32_t)mode << 17);
    mwrite32(LAPIC_BASE + 0x320, config);
}

/** @brief Maskiert den xAPIC LINT0 */
attr(unused)
static inline void xapic_mask_lint0(){
    uint32_t lreg = mread32(LAPIC_BASE+0x350);
    lreg |= (1 << 16);
    mwrite32(LAPIC_BASE+0x350, lreg);
}

/** @brief Demaskiert den xAPIC LINT0 */
attr(unused)
static inline void xapic_unmask_lint0(){
    uint32_t lreg = mread32(LAPIC_BASE+0x350);
    lreg &= ~(1 << 16);
    mwrite32(LAPIC_BASE+0x350, lreg);
}

/** @brief Maskiert den xAPIC LINT1 */
attr(unused)
static inline void xapic_mask_lint1(){
    uint32_t lreg = mread32(LAPIC_BASE+0x360);
    lreg |= (1 << 16);
    mwrite32(LAPIC_BASE+0x360, lreg);
}

/** @brief Demaskiert den xAPIC LINT1 */
attr(unused)
static inline void xapic_unmask_lint1(){
    uint32_t lreg = mread32(LAPIC_BASE+0x360);
    lreg &= ~(1 << 16);
    mwrite32(LAPIC_BASE+0x360, lreg);
}

/** @brief Maskiert den xAPIC ERROR */
attr(unused)
static inline void xapic_mask_error(){
    uint32_t ereg = mread32(LAPIC_BASE+0x370);
    ereg |= (1 << 16);
    mwrite32(LAPIC_BASE+0x370, ereg);
}

/** @brief Demaskiert den xAPIC ERROR */
attr(unused)
static inline void xapic_unmask_error(){
    uint32_t ereg = mread32(LAPIC_BASE+0x370);
    ereg &= ~(1 << 16);
    mwrite32(LAPIC_BASE+0x370, ereg);
}

/** @brief Maskiert den xAPIC Performance Counter */
attr(unused)
static inline void xapic_mask_perfcount(){
    uint32_t lreg = mread32(LAPIC_BASE+0x340);
    lreg |= (1 << 16);
    mwrite32(LAPIC_BASE+0x340, lreg);
}

/** @brief Demaskiert den xAPIC Performance Counter */
attr(unused)
static inline void xapic_unmask_perfcount(){
    uint32_t lreg = mread32(LAPIC_BASE+0x340);
    lreg &= ~(1 << 16);
    mwrite32(LAPIC_BASE+0x340, lreg);
}

/** @brief Maskiert den xAPIC Thermal Sensor */
attr(unused)
static inline void xapic_mask_thermal(){
    uint32_t lreg = mread32(LAPIC_BASE+0x330);
    lreg |= (1 << 16);
    mwrite32(LAPIC_BASE+0x330, lreg);
}

/** @brief Demaskiert den xAPIC Thermal Sensor */
attr(unused)
static inline void xapic_unmask_thermal(){
    uint32_t lreg = mread32(LAPIC_BASE+0x330);
    lreg &= ~(1 << 16);
    mwrite32(LAPIC_BASE+0x330, lreg);
}

/** @brief Richtet den xAPIC ERROR ein */
attr(unused)
static inline void xapic_setup_error(uint8_t vector){
    uint32_t config = (uint32_t)vector;
    mwrite32(LAPIC_BASE + 0x370, config);
}

/** @brief Richtet den xAPIC Performance Counter ein */
attr(unused)
static inline void xapic_setup_perfcount(uint8_t vector){
    uint32_t config = (uint32_t)vector;
    mwrite32(LAPIC_BASE + 0x340, config);
}

/** @brief Richtet den xAPIC Thermal Sensor ein */
attr(unused)
static inline void xapic_setup_thermal(uint8_t vector){
    uint32_t config = (uint32_t)vector;
    mwrite32(LAPIC_BASE + 0x330, config);
}

/** @brief Liest das xAPIC Error Handling Register aus */
static inline uint8_t xapic_readout_err(){
    return (uint8_t)(mread32(LAPIC_BASE + 0x280));
}

/** @brief Löscht das ESR Register */
static inline void xapic_clear_esr(){
    mwrite32(LAPIC_BASE + 0x280, 0);
}

/** @brief Sendet einen IPI mit angegebenen Flags */
static inline void xapic_send_ipi(uint32_t dest, uint32_t flags, uint8_t vector){
    uint32_t hi = (dest << 24);
    uint32_t lo = flags | vector;

    mwrite32(LAPIC_BASE + 0x310, hi);
    mwrite32(LAPIC_BASE + 0x300, lo);

    int saftey = 10000;
    while ((mread32(LAPIC_BASE + 0x300) & (1 << 12)) && --saftey) pause();

    if (unlikely(saftey == 0)){
        // Irgendwas hier machen eventuell
        kpanic("Your LAPIC (xAPIC) seems to be not working correctly...");
    }
}

/** @brief Liest das LAPIC Initial Count Register aus */
static inline uint32_t xapic_readout_initial(){
    return mread32(LAPIC_BASE + 0x380);
}

/** @brief Liest das Current Count Register aus */
static inline uint32_t xapic_readout_count(){
    return mread32(LAPIC_BASE + 0x390);
}

/** @brief Setzt Initial Count */
static inline void xapic_set_initial(uint32_t c){
    mwrite32(LAPIC_BASE + 0x380, c);
}

/* =========== ERROR Handling ========= */

static lerr_func_t lerr_func;
static lvoid_func  lerr_clear_func;

uint8_t lapic_err_readout(){
    lerr_clear_func(); // Damit es richtig gelesen werden kann
    return lerr_func();
}

void lapic_err_clear(){
    lerr_clear_func();
}

/* ============ PUBLIC API ============ */

attr(hot, always_inline)
void lapic_eoi(){
    eoi();
}

void lapic_mask_timer(){
    mask_timer();
}

void lapic_unmask_timer(){
    umask_timer();
}

void lapic_mask_lint0(){
    mask_lint0();
}

void lapic_unmask_lint0(){
    umask_lint0();
}

void lapic_mask_lint1(){
    mask_lint1();
}

void lapic_unmask_lint1(){
    umask_lint1();
}

void lapic_mask_thermal(){
    mask_thermal();
}

void lapic_unmask_thermal(){
    umask_thermal();
}

void lapic_mask_error(){
    mask_error();
}

void lapic_unmask_error(){
    umask_error();
}

void lapic_mask_perfcount(){
    mask_perfcount();
}

void lapic_unmask_perfcount(){
    umask_perfcount();
}

// Spezial Funktionen welche nicht häufig gebraucht werden

uint32_t lapic_get_id(){
    if (likely(cpu_get_feature_flags() & CPU_FEATURE_X2APIC)){
        return x2apic_get_id();
    } else {
        return xapic_get_id();
    }
}

void lapic_setup_timer(uint8_t vector, uint8_t mode){
    if (likely(cpu_get_feature_flags() & CPU_FEATURE_X2APIC)){
        x2apic_setup_timer(vector, mode);
    } else {
        xapic_setup_timer(vector, mode);
    }
}

void lapic_setup_thermal(uint8_t vector){
    if (likely(cpu_get_feature_flags() & CPU_FEATURE_X2APIC)){
        x2apic_setup_thermal(vector);
    } else {
        xapic_setup_thermal(vector);
    }
}

void lapic_setup_perfcount(uint8_t vector){
    if (likely(cpu_get_feature_flags() & CPU_FEATURE_X2APIC)){
        x2apic_setup_perfcount(vector);
    } else {
        xapic_setup_perfcount(vector);
    }
}

void lapic_setup_error(uint8_t vector){
    if (likely(cpu_get_feature_flags() & CPU_FEATURE_X2APIC)){
        x2apic_setup_error(vector);
    } else {
        xapic_setup_error(vector);
    }
}

// Ändert die Verteilung der APIs
void _lapic_bind_ops(bool use_x2apic){
    if (likely(use_x2apic)){
        eoi             = x2apic_eoi;
        mask_error      = x2apic_mask_error;
        mask_lint0      = x2apic_mask_lint0;
        mask_lint1      = x2apic_mask_lint1;
        mask_timer      = x2apic_mask_timer;
        mask_thermal    = x2apic_mask_thermal;
        mask_perfcount  = x2apic_mask_perfcount;
        umask_error     = x2apic_unmask_error;
        umask_lint0     = x2apic_unmask_lint0;
        umask_lint1     = x2apic_unmask_lint1;
        umask_timer     = x2apic_unmask_timer;
        umask_thermal   = x2apic_unmask_thermal;
        umask_perfcount = x2apic_unmask_perfcount;
        lerr_func       = x2apic_readout_err;
        lerr_clear_func = x2apic_clear_esr;
        lipi            = x2apic_send_ipi;
        ltimer_rdcount  = x2apic_readout_count;
        ltimer_rdinital = x2apic_readout_initial;
        ltimer_setinitial = x2apic_set_initial;
    } else {
        eoi             = xapic_eoi;
        mask_error      = xapic_mask_error;
        mask_lint0      = xapic_mask_lint0;
        mask_lint1      = xapic_mask_lint1;
        mask_timer      = xapic_mask_timer;
        mask_thermal    = xapic_mask_thermal;
        mask_perfcount  = xapic_mask_perfcount;
        umask_error     = xapic_unmask_error;
        umask_lint0     = xapic_unmask_lint0;
        umask_lint1     = xapic_unmask_lint1;
        umask_timer     = xapic_unmask_timer;
        umask_thermal   = xapic_unmask_thermal;
        umask_perfcount = xapic_unmask_perfcount;
        lerr_func       = xapic_readout_err;
        lerr_clear_func = xapic_clear_esr;
        lipi            = xapic_send_ipi;
        ltimer_rdcount  = xapic_readout_count;
        ltimer_rdinital = xapic_readout_initial;
        ltimer_setinitial = xapic_set_initial;
    }
}

// Interne x2APIC Deaktivierung
static inline void __lx2disable(){

    // Virtuell
    uint64_t ff = cpu_get_feature_flags();
    ff &= ~CPU_FEATURE_X2APIC;
    _cpu_set_feature_flags(ff);

    // Physisch
    uint64_t msr = _x2apic_read(0x1B);

    // Wenn der x2APIC schon deaktiviert ist einfach diesen Schritt überspringen
    if (unlikely(!(msr & (1 << 10)))) goto xapic_init;
    msr &= ~((1ULL << 10) | (1ULL << 11));
    _x2apic_write(0x1B, msr);
    

    // Warten damit der LAPIC Zeit zum reagieren hat
    for (int i = 0; i < 4; i++) pause();

xapic_init:
    _lapic_bind_ops(false);
    msr = _x2apic_read(0x1B);
    msr |= ((1ULL << 11));
    _x2apic_write(0x1B, msr);

    for(int i = 0; i < 4; i++) pause();
}

// Aktiviert den x2APIC
static inline void __lx2enable(){
    cli();
    // Virtuell
    uint64_t ff = cpu_get_feature_flags();
    ff |= CPU_FEATURE_X2APIC;
    _cpu_set_feature_flags(ff);

    // Physisch
    uint64_t msr = _x2apic_read(0x1B);

    // Wenn der x2APIC schon aktiviert ist einfach diesen Schritt überspringen
    if (unlikely((msr & (1 << 11)) && (msr & (1 << 10)))) return;
    msr &= ~((1ULL << 10));
    _x2apic_write(0x1B, msr);
    
    // Warten damit der LAPIC Zeit zum reagieren hat
    for (int i = 0; i < 4; i++) pause();

    msr = _x2apic_read(0x1B);
    msr |= ((1ULL << 10) | (1ULL << 11));
    _x2apic_write(0x1B, msr);

    for(int i = 0; i < 4; i++) pause();
    sti();

}

void _lapic_disable_x2apic(){
    // Diese Funktion deaktiviert den x2APIC virtuell als auch physisch
    cli();
    __lx2disable();
    sti(); // Interrupts wieder aktivieren

    // Wieder kurze Pause zum LAPIC INIT
    for (int i = 0; i < 4; i++) pause();
}

void __lapic_init(){
    uint32_t eax, ebx, ecx, edx;    // Lokale Register
    
    // Zuerst ermitteln was dieses System unterstüzt
    cpuid(1, 0, &eax, &ebx, &ecx, &edx);
    if (unlikely((edx & (1 << 9)) == 0)) kpanic("There seems to be no APIC Support. Change to Linux or some idk how you even got this Running");
    if (unlikely((ecx & (1 << 21)) == 0)) {
        // Deaktiviere den x2APIC
        __lx2disable();
    } else {
        // Aktiviere den x2APIC
        __lx2enable();
        _lapic_bind_ops(true);
    }
}

void lapic_send_ipi(
    uint32_t destination,
    lapic_ipi_destination_mode desmode,
    lapic_ipi_deliver_mode delmode,
    lapic_ipi_destination_shorthand desshort,
    lapic_ipi_trigger_mode trigmode,
    lapic_ipi_level level,
    uint8_t vector
){
    uint32_t flags = desmode | delmode | desshort | trigmode | level;
    lipi(destination, flags, vector);
}

bool lapic_is_using_x2apic(){
    uint64_t ff = cpu_get_feature_flags();
    return (ff & CPU_FEATURE_X2APIC);
}

/* ====== LAPIC TIMER ====== */

void lapic_timer_init(){
    // Timer stoppen
    ltimer_setinitial(0);
}