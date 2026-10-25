#pragma once
#include <stdint.h>
#include <arch/amd64/kernel/std.h>

/** LAPIC Treiber 
 * 
 * 09.05.2026 15:10 */

#define LAPIC_TIMER_MODE_ONE_SHOT       0
#define LAPIC_TIMER_MODE_PERIODIC       1
#define LAPIC_TIMER_MODE_TSC_DEADLINE   2

#define LAPIC_ERROR_SEND_CHECKSUM_ERROR     (1 << 0)
#define LAPIC_ERROR_RECEIVE_CHECKSUM_ERROR  (1 << 1)
#define LAPIC_ERROR_SEND_ACCEPT_ERROR       (1 << 2)
#define LAPIC_ERROR_RECEIVE_ACCEPT_ERROR    (1 << 3)
#define LAPIC_ERROR_REDIRECTABLE_IPI        (1 << 4)
#define LAPIC_ERROR_SEND_ILLEGAL_VECTOR     (1 << 5)
#define LAPIC_ERROR_RECEIVE_ILLEGAL_VECTOR  (1 << 6)
#define LAPIC_ERROR_ILLEGAL_REGISTER_ADDRESS (1 << 7)

typedef enum {
    LAPIC_IPI_DELIVER_MODE_FIXED =              (0b000 << 8),
    LAPIC_IPI_DELIVER_MODE_LOWEST_PRIORITY =    (0b001 << 8),
    LAPIC_IPI_DELIVER_MODE_SMI =                (0b010 << 8),
    LAPIC_IPI_DELIVER_MODE_NMI =                (0b100 << 8),
    LAPIC_IPI_DELIVER_MODE_INIT =               (0b101 << 8),
    LAPIC_IPI_DELIVER_MODE_START_UP =           (0b110 << 8)
} lapic_ipi_deliver_mode;

typedef enum {
    LAPIC_IPI_DESTINATION_MODE_PHYSICAL = 0,
    LAPIC_IPI_DESTINATION_MODE_LOGICAL = (1 << 11)
} lapic_ipi_destination_mode;

typedef enum {
    LAPIC_IPI_LEVEL_ASSERT = (1 << 14),
    LAPIC_IPI_LEVEL_DEASSERT = 0
} lapic_ipi_level;

typedef enum {
    LAPIC_IPI_TRIGGER_MODE_EDGE = 0,
    LAPIC_IPI_TRIGGER_MODE_LEVEL = (1 << 15)
} lapic_ipi_trigger_mode;

typedef enum {
    LAPIC_IPI_SHORTHAND_NO_SHORTHAND = 0,
    LAPIC_IPI_SHORTHAND_SELF = (0b01 << 18),

    // All Including Self
    LAPIC_IPI_SHORTHAND_ALL_I_S = (0b10 << 18),

    // All Excluding Self
    LAPIC_IPI_SHORTHAND_ALL_E_S = (0b11 << 18)
} lapic_ipi_destination_shorthand;


/*** 
 * @brief Erstellt die 32 Bit physiche LAPIC Adresse für einen Kern 
 * @param cpuid (uint8_t) Die Physische ID des Kerns welcher verwendet werden soll (Wenn DM = 0)
 * @param rh (1 oder 0) Entscheided ob der Interrupt an den Kern mit wenigster Last umgeleitet werden kann (1 = Erlaubt) 
 * @param dm (1 oder 0) Gibt an ob eine Gruppe an CPUs verwendet werden soll (1) oder ein Kern angesprochen werden soll*/
#define LAPIC_ADDR(cpuid, rh, dm) (0xFEE00000 | ((uint32_t)(cpuid) << 12) | ((uint32_t)(rh) << 3) | ((uint32_t)(dm) << 2))

/** 
 * @brief Für exterme Fälle eines defekten x2APICs gedacht
 * @warning Ausschlislich nur dafür verwenden! Diese Funktion modifiziert hardware Parameter
 * @note Deaktiviert den x2APIC komplett */
void _lapic_disable_x2apic();

/** 
 * @brief LAPIC End Of Interrupt
 * @note Beendet den Interrupt */
attr(hot, always_inline)
void lapic_eoi();

/**
 * @brief Maskiert den Timer am LAPIC */
void lapic_mask_timer();

/**
 * @brief Demaskiert den Timer am LAPIC */
void lapic_unmask_timer();

/**
 * @brief Maskiert den Thermal Sensor am LAPIC */
void lapic_mask_thermal();

/**
 * @brief Demaskiert den Thermal Sensor am LAPIC */
void lapic_unmask_thermal();

/**
 * @brief Maskiert die LINT0 Pin am LAPIC */
void lapic_mask_lint0();

/**
 * @brief Demaskiert die LINT0 am LAPIC */
void lapic_unmask_lint0();

/**
 * @brief Maskiert die LINT1 Pin am LAPIC */
void lapic_mask_lint1();

/**
 * @brief Demaskiert die LINT1 am LAPIC */
void lapic_unmask_lint1();

/**
 * @brief Maskiert den Error Vektor am LAPIC */
void lapic_mask_error();

/**
 * @brief Demaskiert den Error Vektor am LAPIC */
void lapic_unmask_error();

/**
 * @brief Maskiert den Performance Counter am LAPIC */
void lapic_mask_perfcount();

/**
 * @brief Demaskiert den Performance Counter am LAPIC */
void lapic_unmask_perfcount();

/* Ruft die LAPIC ID ab */
uint32_t lapic_get_id();

/** 
 * @brief Richtet den LAPIC Timer ein 
 * @param vector Der IDT Vektor auf welchen der Timer triggern soll 
 * @param mode Der Modus in welchen er Laufen soll (siehe LAPIC_TIMER_MODE*) */
void lapic_setup_timer(uint8_t vector, uint8_t mode);

/** 
 * @brief Richtet den LAPIC Thermal Sensor ein
 * @param vector Der Vektor auf welchen der Thermal Sensor triggern soll */
void lapic_setup_thermal(uint8_t vector);

/** 
 * @brief Richtet den LAPIC Error Vektor ein
 * @param vector Der Vektor auf welchen der Error Vektor triggern soll */
void lapic_setup_error(uint8_t vector);

/** 
 * @brief Richtet den LAPIC Performance Counter ein
 * @param vector Der Vektor auf welchen der Performance Counter triggern soll */
void lapic_setup_perfcount(uint8_t vector);

/** 
 * @brief Deaktiviert den x2APIC für den Kern welcher diese Funktion ausführt
 * @warning Nur im absoluten Notfall ausführen als Fallback */
void _lapic_disable_x2apic();

/**
 * @brief Liest das Error Status Register des LAPICs aus
 * @note In kombination mit LAPIC_ERROR_* verwenden
 * @return 8 Bit Error Wert */
uint8_t lapic_err_readout();

/**
 * @brief Bereinigt das LAPIC Error Status Register */
void lapic_err_clear();

/** 
 * @brief Sendet einen IPI (Inter Processor Interrupt) 
 * @param destination Je nach ausgewählten Mode die Ziel Id des Kerns
 * @param desmode Der Modus in welchen das destination Feld verarbeitet werden soll
 * @param delmode Der Modus in welchen der IPI zugestellt werden soll 
 * @param desshort Die gewünschte Destination Shorthand
 * @param trigmode Der gewünschte Trigger Mode
 * @param level Das gewünschte Interrupt Level
 * @param vector Der Vektor auf welchen der IPI empfangen werden soll */
void lapic_send_ipi(
    uint32_t destination,
    lapic_ipi_destination_mode desmode,
    lapic_ipi_deliver_mode delmode,
    lapic_ipi_destination_shorthand desshort,
    lapic_ipi_trigger_mode trigmode,
    lapic_ipi_level level,
    uint8_t vector
);

/** @brief Gibt an ob der ausführende Kern den x2APIC aktiviert hat
 * @return true wenn ja | false wenn nein */
bool lapic_is_using_x2apic();