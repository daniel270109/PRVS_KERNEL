#include <arch/amd64/kernel/debug/serial.h>
#include <stdbool.h>

#define COM1 0x3F8

static inline void outb(uint16_t port, uint8_t value)
{
    asm volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;

    asm volatile (
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

void serial_init(void)
{
    // Disable interrupts
    outb(COM1 + 1, 0x00);

    // Enable DLAB
    outb(COM1 + 3, 0x80);

    // Baudrate divisor = 3 -> 38400 Baud
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);

    // 8 bits, no parity, one stop bit
    outb(COM1 + 3, 0x03);

    // Enable FIFO, clear FIFO, 14-byte threshold
    outb(COM1 + 2, 0xC7);

    // RTS + DTR
    outb(COM1 + 4, 0x0B);
}

void serial_putc(char c)
{
    // Wait until transmit holding register is empty
    while (!(inb(COM1 + 5) & 0x20))
        asm volatile ("pause");

    outb(COM1, (uint8_t)c);
}

void serial_write(const char *str)
{
    while (*str)
        serial_putc(*str++);
}

static void serial_put_unsigned(uint64_t value, uint32_t base)
{
    char buffer[32];
    uint32_t i = 0;

    if (value == 0) {
        serial_putc('0');
        return;
    }

    while (value) {
        uint32_t digit = value % base;

        if (digit < 10)
            buffer[i++] = '0' + digit;
        else
            buffer[i++] = 'A' + (digit - 10);

        value /= base;
    }

    while (i)
        serial_putc(buffer[--i]);
}

static void serial_put_signed(int64_t value)
{
    if (value < 0) {
        serial_putc('-');
        serial_put_unsigned((uint64_t)(-value), 10);
    } else {
        serial_put_unsigned((uint64_t)value, 10);
    }
}

// Hilfsfunktion für Null-Padding
static void serial_put_unsigned_padded(uint64_t value, uint32_t base, uint32_t width, char pad_char) {
    char buffer[32];
    uint32_t i = 0;

    if (value == 0) {
        buffer[i++] = '0';
    } else {
        while (value) {
            uint32_t digit = value % base;
            if (digit < 10)
                buffer[i++] = '0' + digit;
            else
                buffer[i++] = 'A' + (digit - 10);
            value /= base;
        }
    }

    // Auffüllen mit dem Pad-Zeichen (z.B. '0') bis zur gewünschten Breite
    while (i < width) {
        buffer[i++] = pad_char;
    }

    // Rückwärts ausgeben
    while (i) {
        serial_putc(buffer[--i]);
    }
}

// Das eigentliche printf, das va_list akzeptiert
void vserial_printf(const char *fmt, va_list args) {
    while (*fmt) {
        if (*fmt != '%') {
            serial_putc(*fmt++);
            continue;
        }

        fmt++;

        // Breite und Padding parsen (z.B. bei %08X)
        char pad_char = ' ';
        uint32_t width = 0;
        
        if (*fmt == '0') {
            pad_char = '0';
            fmt++;
        }
        
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }

        // Längen-Modifikator parsen (z.B. ll für long long)
        bool is_long_long = false;
        if (*fmt == 'l') {
            if (*(fmt + 1) == 'l') {
                is_long_long = true;
                fmt += 2;
            } else {
                fmt++; // Einzelnes 'l' ignorieren wir hier der Einfachheit halber
            }
        }

        switch (*fmt) {
            case '%':
                serial_putc('%');
                break;
            case 'c':
                serial_putc((char)va_arg(args, int));
                break;
            case 's': {
                const char *str = va_arg(args, const char *);
                serial_write(str);
                break;
            }
            case 'd':
                // Bei negativen Zahlen und Padding müsste man das Vorzeichen beachten
                if (is_long_long) serial_put_signed(va_arg(args, long long));
                else serial_put_signed(va_arg(args, int));
                break;
            case 'u':
                if (is_long_long) serial_put_unsigned_padded(va_arg(args, unsigned long long), 10, width, pad_char);
                else serial_put_unsigned_padded(va_arg(args, unsigned int), 10, width, pad_char);
                break;
            case 'x':
            case 'X':
                if (is_long_long) serial_put_unsigned_padded(va_arg(args, unsigned long long), 16, width, pad_char);
                else serial_put_unsigned_padded(va_arg(args, unsigned int), 16, width, pad_char);
                break;
            case 'p':
                serial_write("0x");
                serial_put_unsigned_padded((uint64_t)va_arg(args, void *), 16, width ? width : 16, '0');
                break;
            default:
                serial_putc('%');
                serial_putc(*fmt);
                break;
        }
        fmt++;
    }
}

// Der Wrapper für normale Aufrufe
void serial_printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vserial_printf(fmt, args);
    va_end(args);
}

/*void serial_printf(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);

    while (*fmt) {

        if (*fmt != '%') {
            serial_putc(*fmt++);
            continue;
        }

        fmt++;

        switch (*fmt) {

            case '%':
                serial_putc('%');
                break;

            case 'c':
                serial_putc((char)va_arg(args, int));
                break;

            case 's': {
                const char *str = va_arg(args, const char *);
                serial_write(str);
                break;
            }

            case 'd':
                serial_put_signed(va_arg(args, int));
                break;

            case 'u':
                serial_put_unsigned(va_arg(args, unsigned int), 10);
                break;

            case 'x':
            case 'X':
                serial_put_unsigned(va_arg(args, unsigned int), 16);
                break;

            case 'l':
                if (*(fmt + 1) == 'l') {
                    fmt += 2;

                    if (*fmt == 'u')
                        serial_put_unsigned(
                            va_arg(args, unsigned long long),
                            10
                        );
                    else if (*fmt == 'x' || *fmt == 'X')
                        serial_put_unsigned(
                            va_arg(args, unsigned long long),
                            16
                        );
                    else if (*fmt == 'd')
                        serial_put_signed(
                            va_arg(args, long long)
                        );
                }
                break;

            case 'p':
                serial_write("0x");
                serial_put_unsigned(
                    (uint64_t)va_arg(args, void *),
                    16
                );
                break;

            default:
                serial_putc('%');
                serial_putc(*fmt);
                break;
        }

        fmt++;
    }

    va_end(args);
}*/