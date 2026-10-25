/* RANDOM INTERFACE AMD64 */

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <std/defs.h>

/* Ruft ein RANDOM 8 BIT UINT ab */
uint8_t getrandom8();

/* Ruft ein RANDOM 16 BIT UINT ab */
uint16_t getrandom16();

/* Ruft ein RANDOM 32 BIT UINT ab */
uint32_t getrandom32();

/* Ruft ein RANDOM 64 BIT UINT ab */
uint64_t getrandom64();

/* Aktiviert/Deaktiviert RDSEED */
void rand_set_rdseed(uint32_t vcid, bool enable);

/* Ruft ein RANDOM 8 BIT UINT ab (fast Variante mit vcid) */
uint8_t getrandom8f(uint32_t vcid);

/* Ruft ein RANDOM 16 BIT UINT ab (fast Variante mit vcid) */
uint16_t getrandom16f(uint32_t vcid);

/* Ruft ein RANDOM 32 BIT UINT ab (fast Variante mit vcid) */
uint32_t getrandom32f(uint32_t vcid);

/* Ruft ein RANDOM 64 BIT UINT ab (fast Variante mit vcid) */
uint64_t getrandom64f(uint32_t vcid);