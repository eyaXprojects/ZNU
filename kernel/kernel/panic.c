#include <stdarg.h>
#include <arch/x86_64/cpu.h>
#include <znu/kernel.h>
#include <znu/klog.h>

void kpanic(const char *fmt, ...)
{
    va_list ap;

    kprintf("\n*** ZNU KERNEL PANIC ***\n");
    va_start(ap, fmt);
    kvprintf(fmt, ap);
    va_end(ap);
    kprintf("\nSystem halted.\n");
    cpu_halt_forever();
}
