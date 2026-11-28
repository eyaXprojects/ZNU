#ifndef ZNU_KERNEL_H
#define ZNU_KERNEL_H

void kmain(void) __attribute__((noreturn));
void kpanic(const char *fmt, ...) __attribute__((noreturn, format(printf, 1, 2)));

#endif
