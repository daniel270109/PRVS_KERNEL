/* Diver Manager 
 * Main Teil
 * Prinzip erklärt in drvman.h, zu faul hier reinzukopieren. 
 * 
 * 26.10.26 16:36 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <std/defs.h>
#include <drivers/stddi/stddi.h>
#include <drivers/drvman/drvman.h>

static uint32_t drvcount[DRVMAN_N_DRIVERS];

// Initialisiert den Treiber Manager
