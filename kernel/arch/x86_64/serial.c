/* Polled 16550 UART driver for COM1: the earliest debug output channel. */
#include <stdint.h>
#include <arch/x86_64/cpu.h>
#include <arch/x86_64/serial.h>

#define COM1 0x3F8

static bool serial_present;

bool serial_init(void)
{
    outb(COM1 + 1, 0x00);        /* no UART interrupts (polled) */
    outb(COM1 + 3, 0x80);        /* DLAB on */
    outb(COM1 + 0, 0x01);        /* divisor 1 = 115200 baud */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);        /* 8N1, DLAB off */
    outb(COM1 + 2, 0xC7);        /* enable and clear FIFOs */
    outb(COM1 + 4, 0x1E);        /* loopback mode for self-test */
    outb(COM1 + 0, 0xAE);
    if (inb(COM1 + 0) != 0xAE) { /* no UART here (common on real PCs) */
        serial_present = false;
        return false;
    }
    outb(COM1 + 4, 0x0F);        /* normal operation */
    serial_present = true;
    return true;
}

static void serial_putc_raw(char c)
{
    /* Bounded wait so a stuck UART can never hang the kernel. */
    for (unsigned i = 0; i < 100000; i++) {
        if (inb(COM1 + 5) & 0x20)
            break;
        cpu_relax();
    }
    outb(COM1, (uint8_t)c);
}

void serial_putc(char c)
{
    if (!serial_present)
        return;
    if (c == '\n')
        serial_putc_raw('\r');
    serial_putc_raw(c);
}
