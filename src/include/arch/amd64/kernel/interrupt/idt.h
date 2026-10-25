/* IDT Interface AMD64 */

#include <stdint.h>
#include <stdbool.h>

/* ++++ REGELN ZU IDT INTERFACE ++++ 
 * 1. JEDER direkte Handler (Kontextlos) MUSS in der lage sein den Interrupt zu beenden 
 * 2. JEDER indirekte Handler (Kontext) darf NIE den Interrupt selbst beenden 
 * 3. Der Rückgabewert aus irq_alloc darf NIE extern modifiziert werden
 * 4. Die Rückgabe aus irq_alloc sollte auf einen Fehler immer geprüft werden
 * 5. Es darf NIE in irq_alloc als Miximum 255 angefordert werden */

typedef void (*irqctx_handler_t)(void *ctx);

/** 
 * @brief Gibt an welcher Vektor der Allokator vergeben hat 
 * @param alloc Die 32 Bit Nummer aus irq_alloc */
#define IRQ_ALLOC_GET_VECTOR(alloc) (alloc & 0xFF)

/**
 * @brief Gibt an wie viele Vektoren der Allokator vergeben hat
 * @param alloc Die 32 Bit Nummer aus irq_alloc */
#define IRQ_ALLOC_GET_N_VECTORS(alloc) ((alloc >> 8U) & 0xFF)

/**
 * @brief Gibt an ob ein Fehler in der Allokation passiert ist 
 * @param alloc Die 32 Bit Nummer aus irq_alloc */
#define IRQ_ALLOC_ERROR(alloc) (alloc & (1U << 16))

/** 
 * @brief Gibt an ob die Maximale Anzahl an angefordertern Vektoren vergeben wurde
 * @param alloc Die 32 Bit Nummer aus irq_alloc */
#define IRQ_ALLOC_MAX(alloc) (alloc & (1U << 17))

/**
 * @brief Registriert einen Kernel Trap Handler
 * @param vector Der Vektor welcher registriert werden soll 
 * @param func Der Handler welcher direkt aufgerufen werden soll 
 * @param masked Gibt an ob der Vektor nach registrieren maskiert sein soll (true = Ja) */
void irq_register_ktrap(uint8_t vector, void* func, bool masked);

/**
 * @brief Registriert einen Kernel Gate Handler
 * @param vector Der Vektor welcher registriert werden soll 
 * @param func Der Handler welcher direkt aufgerufen werden soll 
 * @param masked Gibt an ob der Vektor nach registrieren maskiert sein soll (true = Ja)*/
void irq_register_kgate(uint8_t vector, void* func, bool masked);

/**
 * @brief Registriert einen Kernel Trap Handler mit Kontext
 * @param vector Der Vektor welcher registriert werden soll 
 * @param func Der Handler welcher aufgerufen werden soll 
 * @param masked Gibt an ob der Vektor nach registrieren maskiert sein soll (true = Ja)*/
void irqctx_register_ktrap(uint8_t vector, irqctx_handler_t func, void* ctx, bool masked);

/**
 * @brief Registriert einen Kernel Gate Handler mit Kontext
 * @param vector Der Vektor welcher registriert werden soll 
 * @param func Der Handler welcher aufgerufen werden soll 
 * @param masked Gibt an ob der Vektor nach registrieren maskiert sein soll (true = Ja) */
void irqctx_register_kgate(uint8_t vector, irqctx_handler_t func, void* ctx, bool masked);

/**
 * @brief Registriert einen User Trap Handler mit Kontext
 * @param vector Der Vektor welcher registriert werden soll 
 * @param func Der Handler welcher aufgerufen werden soll 
 * @param masked Gibt an ob der Vektor nach registrieren maskiert sein soll (true = Ja) */
void irqctx_register_utrap(uint8_t vector, irqctx_handler_t func, void* ctx, bool masked);

/**
 * @brief Registriert einen User Gate Handler mit Kontext
 * @param vector Der Vektor welcher registriert werden soll 
 * @param func Der Handler welcher aufgerufen werden soll 
 * @param masked Gibt an ob der Vektor nach registrieren maskiert sein soll (true = Ja) */
void irqctx_register_ugate(uint8_t vector, irqctx_handler_t func, void* ctx, bool masked);

/**
 * @brief Invalidiert/Maskiert einen Handler
 * @note Sowohl für Trap/Gate/User/Kernel | Entfernt das Present Bit
 * @warning Wenn inkorrekt aufgerufen können Fehler entstehen. Vektor sollte maskiert sein vor aufrufen dieser Funktion
 * @param vector Der Vektor welcher invalidiert werden soll 
 * @attention Ein versuch einen gesperten Vektor (0-31, 72) freizugeben geht nicht durch */
void irq_mask(uint8_t vector);

/**
 * @brief Validiert/Demaskiert einen Handler
 * @note Sowohl für Trap/Gate/User/Kernel | Setzt das Present Bit
 * @warning Wenn inkorrekt aufgerufen können Fehler entstehen.
 * @param vector Der Vektor welcher validiert werden soll 
 * @attention Ein versuch einen gesperten Vektor (0-31, 72) freizugeben geht nicht durch */
void irq_unmask(uint8_t vector);

// Allokator

/**
 * @brief Befreit angegebene Vektoren
 * @param alloc Der original Rückgabewert aus irq_alloc
 * @attention alloc wird innerhalb der Funktion kontrolliert 
 * @warning NICHT AUF AKTIVE VEKTOREN ANWENDEN! */
void irq_free(uint32_t alloc);

/**
 * @brief Alloziert Vektoren
 * @attention DER RÜCKGABEWERT MUSS GEMERKT WERDEN
 * @note Um die Vektoren oder andere Infos zu bekommen sollten die IRQ_ALLOC Makros verwendet werden
 * @param min Das Minimum was am stück alloziert werden darf. Unter dieser grenze Bricht es ab
 * @param max Das gewünschte Maximum an allozierten Vektoren */
uint32_t irq_alloc(uint8_t min, uint8_t max);