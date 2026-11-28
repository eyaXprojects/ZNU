#ifndef ZNU_ARCH_X86_64_SERIAL_H
#define ZNU_ARCH_X86_64_SERIAL_H

#include <stdbool.h>

bool serial_init(void);      /* false if no working COM1 UART is found */
void serial_putc(char c);

#endif
