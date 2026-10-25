#ifndef SERIAL_H
#define SERIAL_H

#include <stdarg.h>
#include <stdint.h>

void serial_init(void);
void serial_putc(char c);
void serial_write(const char *str);
void serial_printf(const char *fmt, ...);
void vserial_printf(const char *fmt, va_list args);

#endif