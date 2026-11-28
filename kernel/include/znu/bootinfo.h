/*
 * Bootloader-neutral boot information. Only boot/bootinfo_limine.c knows
 * about the Limine protocol; the rest of the kernel uses this interface.
 */
#ifndef ZNU_BOOTINFO_H
#define ZNU_BOOTINFO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum boot_mem_type {
    BOOT_MEM_USABLE,
    BOOT_MEM_RESERVED,
    BOOT_MEM_ACPI_RECLAIMABLE,
    BOOT_MEM_ACPI_NVS,
    BOOT_MEM_BAD,
    BOOT_MEM_LOADER_RECLAIMABLE,
    BOOT_MEM_KERNEL_AND_MODULES,
    BOOT_MEM_FRAMEBUFFER,
    BOOT_MEM_UNKNOWN,
};

struct boot_mem_region {
    uint64_t base;
    uint64_t length;
    enum boot_mem_type type;
};

struct boot_framebuffer {
    void    *addr;               /* virtual address, already mapped */
    uint64_t width, height, pitch;
    uint16_t bpp;
    uint8_t  red_size, red_shift;
    uint8_t  green_size, green_shift;
    uint8_t  blue_size, blue_shift;
};

bool        bootinfo_protocol_ok(void);
const char *bootinfo_loader_name(void);
const char *bootinfo_loader_version(void);
bool        bootinfo_hhdm_offset(uint64_t *out);
bool        bootinfo_framebuffer(struct boot_framebuffer *out);
size_t      bootinfo_mem_region_count(void);
bool        bootinfo_mem_region(size_t index, struct boot_mem_region *out);
const char *boot_mem_type_name(enum boot_mem_type type);

#endif
