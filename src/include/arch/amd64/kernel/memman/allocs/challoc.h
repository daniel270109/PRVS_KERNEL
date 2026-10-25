#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Cache basierter Allokator 
 * Für jede größe ab 16 byte in 16 byte Schritten gibt es einen Pool an Caches 
 * in welchen alloziert wird. 
 * 
 * Gestartet am 30.07.26 19:10 */

#define CHALLOC_LIMIT 2048

/* @brief Alloziert ein neues Objekt
 * @param size Die größe des Objekts
 * @attention Größe darf nicht 2kB überschreiten
 * @return Der neu allozierte Speicher oder NULL bei Fehler */
void* challoc(size_t size);

/* @brief Befreit ein Objekt 
 * @param mem Das Objekt
 * @param size Die Größe des Objekts */
void chfree(void* mem, size_t size);

/* @brief Setzt eine Neue Pool Adresse 
 * @attention Kann nur einmal gesetzt werden, da es nur ein Pool gibt. DER GESAMTBEREICH MUSS GENAU 8 MB groß sein!*/
bool _challoc_set_addr(uintptr_t addr);