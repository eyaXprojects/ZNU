#ifndef ZNU_FBCON_H
#define ZNU_FBCON_H

#include <stdbool.h>
#include <znu/bootinfo.h>

/* Early text console on the boot framebuffer (32 bpp RGB only for now). */
bool fbcon_init(const struct boot_framebuffer *fb);
void fbcon_putc(char c);

#endif
