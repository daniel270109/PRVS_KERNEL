#include <stdint.h>
#include <stddef.h>

/* PAGE ALLOKATOR */


/** @brief Alloziert auf Page Basis mit Größe 
 * @note Die Größe wird intern auf Pages hochgerundet
 * @param size Die gewünschte Größe
 * @return NULL bei einen Fehler, sonst die neue Adresse des Objekts 
 * @attention Es werden PHYSISCHE Adressen vergeben*/
void* pgalloc(size_t size);

/** @brief Befreit einen Bereich welcher vorher mit der Page alloziert wurde
 * @note Die größe wird intern auf Pages hochgerechnet bzw original aus der Page Array genommen
 * @attention Physische Adresse verwenden!!!  */
void pgfree(void* mem);

/** @brief Setzt den Bump Start 
 * @warning Nur einmal setzen in einen Freien Bereich */
void _pgalloc_set_bump_start(uintptr_t bump_start);