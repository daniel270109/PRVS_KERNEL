/* Globaler Scheduler für Threads
 * Muss folgendes sein: 
 * - SMT Aware
 * - SMP Aware 
 * - Ohne Locks
 * - Effizient
 * - Optimiert 
 */

// --- Standard Header ---
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Wenn hier geändert wird muss auch in "idt.c" geändert werden
#define GSCHED_VECTOR 0x50

// Basis der Frequeny wo sich der Scheduler die meiste Zeit aufhalten wird
#define GSCHED_FREQ_BASE 500

// Range in welcher sich die Frequenz verändern kann (+/- von Base)
#define GSCHED_FREQ_RANGE 200