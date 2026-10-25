/* Architekturunabhängiger Spinlock 
 * 
 * Gestartet 11.08.26 13:26 */

#pragma once
#include <stdatomic.h>
#include <arch/amd64/kernel/std.h>
#include <std/defs.h>

typedef struct {
    volatile int locked;
} __attribute__((aligned(64))) spinlock_t;

/** @brief Sperrt den Spinlock */
static void slock(spinlock_t* lock) {
    while (__atomic_test_and_set(&(lock->locked), __ATOMIC_ACQUIRE)) {
        pause(); // Warten, bis der Lock freigegeben wird
    }
}

/** @brief Hebt den Spinlock auf */
static void sunlock(spinlock_t* lock) {
    __atomic_clear(&(lock->locked), __ATOMIC_RELEASE);
}