/* Offizieller Treiber Manager 
 * Ein Subsystem welches zum Managen von Treibern (überraschung) da ist
 * Seine Aufgaben bestehen aus folgendem:
 * - Default Treiber laden
 * - Nach erfolgreiches Default laden auf der Disk nach Treibern suchen
 * - Eventuelle Treiber erneut laden
 * - Treiber verschiedenen Geräten Zuweisen
 * - "drvman" Settings auf Disk verwalten
 * - Falls Disk nicht ansprechbar in DefaultConfig laden 
 *
 * #####################################################
 * ############## STANDRAD TREIBER ENTRY ###############
 * #####################################################
 *
 * INIT: bool [xxxx]_init(void* params) 
 * Erklärung dieser Funktion:
 * [xxxx]           : Der beliebige Treibername
 * void* params     : Eventuelle Parameter die übergeben werden müssen (abhängig von Treiber)
 * -Parameter können unter anderen einfache Adressen oder Strukturen sein- 
 * Was ganz genau der Treiber Parameter sein soll wird vom Treiber selbst bestimmt.
 * 
 * +++++ WICHTIG +++++
 * Ein externer Treiber bestimmt diesen Parameter NICHT!
 * Der Standardtreiber welcher zuerst geladen wird füllt diese Parameterstruct selbst auf.
 * Dokumentation zu was in den Parameterstruct steht findet sich im jeweiligen Standardtreiber.
 * Der externe Treiber bekommt dann diese Struktur übergeben.
 *
 * ++++ BEI NICHT STANDARDISIERTEN TREIBERN ++++
 * Darunter fällt z.b. Grafik
 * Hier kann bekommt der Treiber als Parameter IMMER den MMIO Bereich übergeben in MHHDM Form
 * Somit muss er seine wichtigen Sachen selbst intern ermitteln
 *
 * ++++++ WANN WIRD WAS GELADEN +++++++
 * PCIe wird bei AMD64 Systemem und bei ARM Systemen mit PCIe immer geladen
 * Zusammen mit ACPI/DeviceTree werden folgende Entscheidungen intern getroffen:
 * - 1. Existiert das Gerät?
 * - 2. Hat es einen zugewiesenen standard Treiber?
 * - 3. Hat es einen externen zugewiesenen Treiber?
 * - 4. Ist der externe Treiber funktionsfähig?
 * - 5. Ist genug platz für den externen Treiber?
 * Stimmt Punkt 1 so wird das Gerät in eine Liste eingetragen
 * Stimmt Punkt 2 wird ein Standardtreiber geladen
 * Stimmt Punkt 3 wird der Standardtreiber durch den externen abgelöst, sofern Punkt 4 und 5 wahr sind. 
 *
 * Hat ein Treiber nicht genug Platz auf der Disk, so wird er nicht geladen.
 * 
 * 25.10.26 */

// IDs der einzelnen Hardware Treiber
// Jeder dieser IDs ist ein eigener Funktionspointer Index zum Treiber
// Hier sollte auch ein neuer Treiber für ein Neues gerät eingetragen werden

#include <stdbool.h>
#include <stdint.h>

// Gibt an wie viele Treiberklassen es gibt
#define DRVMAN_N_DRIVERS    6

// HDA ID
#define DRIVER_ID_HDA       0

// PCIe ID
#define DRIVER_ID_PCIE      1

// USB EHCI ID
#define DRIVER_ID_USB_2     2

// USB XHCI ID
#define DRIVER_ID_USB_3     3

// NVME ID
#define DRIVER_ID_NVME      4

// SATA ID
#define DRIVER_ID_SATA      5

// Standard Driver Entry
typedef bool(*drv_init)(void* params);

// Default Device Information
struct {
    uint64_t  drv_data[8];      // Treiber Daten (von Treiber definiert wie was aufgeteilt ist, drvman ignoriert das hier)
    uintptr_t mmio_wnd;         // MMIO Fenster des Gerätes (gecastet auf MHHDM)
    uint32_t  io_addr;          // I/O Adresse des Gerätes (nur für x64, auf arm ignorieren)
    bool      has_io;           // Besitzt das Gerät eine I/O Adresse
    bool      has_mmio;         // Besitzt das Gerät eine MMIO Adresse
    bool      dev_en;           // Ist das Gerät deaktiviert
    
} drvman_dev;

/**
 * @brief Std-Load INIT
 * @note Lädt den Standardtreiber
 * @warning Das Gerät welches geladen werden soll muss nicht in einen definierten zustand sein
 * @param devinfo  */