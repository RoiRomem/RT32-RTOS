#include <cstdint>
#include <stdarg.h>
#include <stdbool.h>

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

extern uint32_t _sstack;
extern uint32_t _estack;

void hardfault_print_c(uint32_t *stack_frame) {
    uint32_t r0  = stack_frame[0];
    uint32_t r1  = stack_frame[1];
    uint32_t r2  = stack_frame[2];
    uint32_t r3  = stack_frame[3];
    uint32_t r12 = stack_frame[4];
    uint32_t lr  = stack_frame[5];
    uint32_t pc  = stack_frame[6];
    uint32_t psr = stack_frame[7];

    uint32_t cfsr = *(volatile uint32_t *)0xE000ED28;
    uint32_t hfsr = *(volatile uint32_t *)0xE000ED2C;

    debug_printf("HardFault occurred!\n");
    debug_printf("R0:   0x%08x\n", r0);
    debug_printf("R1:   0x%08x\n", r1);
    debug_printf("R2:   0x%08x\n", r2);
    debug_printf("R3:   0x%08x\n", r3);
    debug_printf("R12:  0x%08x\n", r12);
    debug_printf("LR:   0x%08x\n", lr);
    debug_printf("PC:   0x%08x\n", pc);
    debug_printf("PSR:  0x%08x\n", psr);
    debug_printf("CFSR: 0x%08x\n", cfsr);
    debug_printf("HFSR: 0x%08x\n", hfsr);
}

/* Call this periodically in your main loop to check for stack overflow */
bool check_stack_overflow(void) {
    if (_sstack != 0xDEADBEEF) {
        debug_printf("WARNING: Stack overflow detected!\n");
        return true;
    }
    return false;
}
}