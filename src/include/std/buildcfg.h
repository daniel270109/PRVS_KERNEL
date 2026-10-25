/* BUILD KONFIGURATION 
 *
 * 05.08.26 17:44 */

/* Gibt an ob der Kernel mit Serial Debug gebaut werden soll 
 * 1 = Mit Serial Debug
 * 0 = Ohne Serial Debug
 * 
 * Ausgeschlossen hiervon sind kritische Fehlerbehandlungen wie Exceptions und Panic */
#define SERIAL_DEBUG        1

/* Gibt die anzahl an Maximal unterstüzten Kernen an 
 * Um so höher die Zahl, desto größer der Kernel
 * Maximum: 32 Bit signed Integer Limit */
#define MAX_CORES           2048

/* Die Page Size 
 * Auf x86 sollte es NIE unter 4kB sein 
 * Wenn irgendwie diese Größe unter 1 Byte geht wird das System ohne vorwarnung abstürzen */
#define PAGE_SIZE           4096

/* Page Shift 
 * Wird automatisch aus dem PAGE_SIZE berechnet */
#define PAGE_SHIFT __builtin_ctzll(PAGE_SIZE)

/* Kernel Version String
 * Kann alles sein */
#define KERNEL_VERSION_STR "Version 1.0 2026"