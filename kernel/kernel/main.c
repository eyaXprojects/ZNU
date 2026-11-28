/* ZNU kernel main: Milestone 1 bring-up. */
#include <stddef.h>
#include <stdint.h>
#include <arch/x86_64/cpu.h>
#include <arch/x86_64/serial.h>
#include <znu/bootinfo.h>
#include <znu/fbcon.h>
#include <znu/kernel.h>
#include <znu/klog.h>

/* Provided by linker.ld. */
extern char __kernel_start[], __kernel_end[];
extern char __text_start[], __text_end[];
extern char __rodata_start[], __rodata_end[];
extern char __data_start[], __bss_end[];

static void log_cpu_state(void)
{
    uint32_t a, b, c, d;
    char vendor[13];

    cpuid(0, 0, &a, &b, &c, &d);
    for (int i = 0; i < 4; i++) {
        vendor[i]     = (char)(b >> (8 * i));
        vendor[4 + i] = (char)(d >> (8 * i));
        vendor[8 + i] = (char)(c >> (8 * i));
    }
    vendor[12] = '\0';

    uint64_t cr0 = read_cr0();
    uint64_t efer = rdmsr(MSR_EFER);
    kinfo("cpu: vendor \"%s\" cr0=%lx cr3=%lx cr4=%lx efer=%lx",
          vendor, cr0, read_cr3(), read_cr4(), efer);

    if (!(cr0 & CR0_PG) || !(efer & EFER_LMA))
        kpanic("CPU is not in 64-bit long mode with paging enabled");
}

static void log_memory_map(void)
{
    size_t count = bootinfo_mem_region_count();
    uint64_t usable = 0;

    kinfo("memory map: %zu regions", count);
    for (size_t i = 0; i < count; i++) {
        struct boot_mem_region r;
        if (!bootinfo_mem_region(i, &r) || r.length == 0)
            continue;
        kprintf("        [%2zu] %016lx-%016lx %s\n", i, r.base,
                r.base + r.length - 1, boot_mem_type_name(r.type));
        if (r.type == BOOT_MEM_USABLE)
            usable += r.length;
    }
    if (usable == 0)
        kpanic("bootloader reported no usable memory");
    kinfo("usable RAM: %lu MiB", usable >> 20);
}

void kmain(void)
{
    /* 1. Earliest output channel. */
    if (serial_init())
        klog_register_sink(serial_putc);

    /* 2. Refuse to continue on a bootloader that ignored our protocol revision. */
    if (!bootinfo_protocol_ok())
        kpanic("bootloader does not support the requested Limine base revision");

    /* 3. Framebuffer console (the only output on most real hardware). */
    struct boot_framebuffer fb;
    bool have_fb = bootinfo_framebuffer(&fb) && fbcon_init(&fb);
    if (have_fb)
        klog_register_sink(fbcon_putc);

    kprintf("\nZNU (Zone Is Not Unix) kernel %s, x86_64\n\n", ZNU_VERSION);
    kinfo("bootloader: %s %s", bootinfo_loader_name(), bootinfo_loader_version());

    if (have_fb)
        kinfo("framebuffer: %lux%lu, %u bpp, pitch %lu, at %p",
              fb.width, fb.height, (unsigned)fb.bpp, fb.pitch, fb.addr);
    else
        kwarn("no usable framebuffer; logging to serial only");

    kinfo("kernel image: %p-%p", (void *)__kernel_start, (void *)__kernel_end);
    kinfo("  text   %p-%p", (void *)__text_start, (void *)__text_end);
    kinfo("  rodata %p-%p", (void *)__rodata_start, (void *)__rodata_end);
    kinfo("  data   %p-%p", (void *)__data_start, (void *)__bss_end);

    uint64_t hhdm;
    if (!bootinfo_hhdm_offset(&hhdm))
        kpanic("bootloader did not provide a higher-half direct map");
    kinfo("HHDM offset: %lx", hhdm);

    log_cpu_state();
    log_memory_map();

    kinfo("ZNU: M1 boot OK");
    kinfo("no interrupt handling yet (Milestone 2); halting CPU");

#ifdef ZNU_TEST
    outb(0xF4, 0x10);   /* QEMU isa-debug-exit: process exits with status 33 */
#endif
    cpu_halt_forever();
}
