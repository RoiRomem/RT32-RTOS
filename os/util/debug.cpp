#include <cstdint>
#include <stdarg.h>

extern "C"
{
    void debug_putc(char c)
    {
        *(volatile uint32_t *)0x4001100C |= (1 << 13) | (1 << 3);
        *(volatile uint32_t *)0x40011004 = c;
    }

    static void print_int(long val, int base, int is_unsigned) {
    char buf[32];
    int i = 0;
    
    if (val == 0) {
        debug_putc('0');
        return;
    }
    
    // Handle signed negative numbers
    if (!is_unsigned && val < 0) {
        debug_putc('-');
        val = -val;
    }
    
    unsigned long uval = (unsigned long)val;
    
    while (uval > 0) {
        int rem = uval % base;
        buf[i++] = (rem < 10) ? ('0' + rem) : ('a' + rem - 10);
        uval /= base;
    }
    
    // Print buffer in reverse order
    while (--i >= 0) {
        debug_putc(buf[i]);
    }
}

// Your custom printf entry point
void debug_printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++; // Skip the '%'
            switch (*fmt) {
                case 's': { // String
                    char *s = va_arg(args, char *);
                    if (!s) s = (char *)"(null)";
                    while (*s) {
                        debug_putc(*s++);
                    }
                    break;
                }
                case 'd': { // Signed integer
                    int d = va_arg(args, int);
                    print_int(d, 10, 0);
                    break;
                }
                case 'u': { // Unsigned integer
                    unsigned int u = va_arg(args, unsigned int);
                    print_int(u, 10, 1);
                    break;
                }
                case 'x': { // Hexadecimal
                    unsigned int x = va_arg(args, unsigned int);
                    print_int(x, 16, 1);
                    break;
                }
                case 'c': { // Single character (promotes to int in varargs)
                    char c = (char)va_arg(args, int);
                    debug_putc(c);
                    break;
                }
                case '%': { // Literal '%'
                    debug_putc('%');
                    break;
                }
                default: { // Fallback for unsupported flags
                    debug_putc('%');
                    debug_putc(*fmt);
                    break;
                }
            }
        } else {
            debug_putc(*fmt);
        }
        fmt++;
    }

    va_end(args);
}
}