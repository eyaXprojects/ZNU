/* Limine boot protocol glue. The only file that includes <limine.h>. */
#include <limine.h>
#include <znu/bootinfo.h>

__attribute__((used, section(".limine_requests_start")))
static volatile LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_bootloader_info_request loader_req = {
    .id = LIMINE_BOOTLOADER_INFO_REQUEST, .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_req = {
    .id = LIMINE_HHDM_REQUEST, .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request fb_req = {
    .id = LIMINE_FRAMEBUFFER_REQUEST, .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_req = {
    .id = LIMINE_MEMMAP_REQUEST, .revision = 0
};

__attribute__((used, section(".limine_requests_end")))
static volatile LIMINE_REQUESTS_END_MARKER;

bool bootinfo_protocol_ok(void)
{
    return LIMINE_BASE_REVISION_SUPPORTED;
}

const char *bootinfo_loader_name(void)
{
    struct limine_bootloader_info_response *r = loader_req.response;
    return (r != NULL && r->name != NULL) ? r->name : "unknown";
}

const char *bootinfo_loader_version(void)
{
    struct limine_bootloader_info_response *r = loader_req.response;
    return (r != NULL && r->version != NULL) ? r->version : "unknown";
}

bool bootinfo_hhdm_offset(uint64_t *out)
{
    struct limine_hhdm_response *r = hhdm_req.response;
    if (r == NULL)
        return false;
    *out = r->offset;
    return true;
}

bool bootinfo_framebuffer(struct boot_framebuffer *out)
{
    struct limine_framebuffer_response *r = fb_req.response;
    if (r == NULL || r->framebuffer_count == 0 || r->framebuffers[0] == NULL)
        return false;

    struct limine_framebuffer *f = r->framebuffers[0];
    if (f->memory_model != LIMINE_FRAMEBUFFER_RGB)
        return false;

    out->addr        = f->address;
    out->width       = f->width;
    out->height      = f->height;
    out->pitch       = f->pitch;
    out->bpp         = f->bpp;
    out->red_size    = f->red_mask_size;
    out->red_shift   = f->red_mask_shift;
    out->green_size  = f->green_mask_size;
    out->green_shift = f->green_mask_shift;
    out->blue_size   = f->blue_mask_size;
    out->blue_shift  = f->blue_mask_shift;
    return true;
}

size_t bootinfo_mem_region_count(void)
{
    struct limine_memmap_response *r = memmap_req.response;
    return (r != NULL) ? (size_t)r->entry_count : 0;
}

static enum boot_mem_type translate_type(uint64_t t)
{
    switch (t) {
    case LIMINE_MEMMAP_USABLE:                 return BOOT_MEM_USABLE;
    case LIMINE_MEMMAP_RESERVED:               return BOOT_MEM_RESERVED;
    case LIMINE_MEMMAP_ACPI_RECLAIMABLE:       return BOOT_MEM_ACPI_RECLAIMABLE;
    case LIMINE_MEMMAP_ACPI_NVS:               return BOOT_MEM_ACPI_NVS;
    case LIMINE_MEMMAP_BAD_MEMORY:             return BOOT_MEM_BAD;
    case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE: return BOOT_MEM_LOADER_RECLAIMABLE;
    case 6: /* kernel/executable and modules; constant name varies by header version */
                                               return BOOT_MEM_KERNEL_AND_MODULES;
    case LIMINE_MEMMAP_FRAMEBUFFER:            return BOOT_MEM_FRAMEBUFFER;
    default:                                   return BOOT_MEM_UNKNOWN;
    }
}

bool bootinfo_mem_region(size_t index, struct boot_mem_region *out)
{
    struct limine_memmap_response *r = memmap_req.response;
    if (r == NULL || index >= r->entry_count || r->entries[index] == NULL)
        return false;
    out->base   = r->entries[index]->base;
    out->length = r->entries[index]->length;
    out->type   = translate_type(r->entries[index]->type);
    return true;
}

const char *boot_mem_type_name(enum boot_mem_type type)
{
    switch (type) {
    case BOOT_MEM_USABLE:             return "usable";
    case BOOT_MEM_RESERVED:           return "reserved";
    case BOOT_MEM_ACPI_RECLAIMABLE:   return "ACPI reclaimable";
    case BOOT_MEM_ACPI_NVS:           return "ACPI NVS";
    case BOOT_MEM_BAD:                return "bad memory";
    case BOOT_MEM_LOADER_RECLAIMABLE: return "bootloader reclaimable";
    case BOOT_MEM_KERNEL_AND_MODULES: return "kernel and modules";
    case BOOT_MEM_FRAMEBUFFER:        return "framebuffer";
    default:                          return "unknown";
    }
}
