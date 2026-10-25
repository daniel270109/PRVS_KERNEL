#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* Defintionen der IDs */
#define GTALLOC_ID_STATIC_USE 0

/* Header zu Page Allokator (Tiny)
 * 
 * 03.05.2026 20:30 */

/* @brief Allokiert kleinere Objekte im angegebenen Bereich
 * 
 * @param size Die größe des Objekts welches allokiert werden soll
 * @param id Die ID des Bereichs welcher genutzt werden soll 
 * 
 * @attention Die ID IMMER auf tmeta_id_count prüfen, sonst korruption!
 * 
 * @return Die Adresse oder NULL */
void* gtalloc(size_t size, uint16_t id);

/* @brief Befreit das angegebene Objekt 
 * 
 * @param obj Das zu befreiende Objekt
 * @param size Die größe des zu befreienden Objekts
 * @param id Die ID des Bereichs in dem sich das Objekt befindet
 * 
 * @attention Niemals eine falsche ID angeben. Dies wird zu absoluter korruption führen!*/
void gtfree(void* obj, size_t size, uint16_t id);

/* @brief Registriert ein neuen Bereich
 *
 * @param addr Die Start-Adresse des Bereichs
 * @param size Die größe des Bereichs */
bool _gtalloc_set_start_addr(uint64_t addr, size_t size);

/* @brief Die anzahl des aktuell registrierten Bereiche + 1 
 * @attention Immer -1 nehmen */
//extern int tmeta_id_counter;