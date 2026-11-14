#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void debug_putc(char c);
void debug_printf(const char *fmt, ...);

#ifdef __cplusplus
}
#endif