# ZNU architecture decisions

ADR-001: Bootloader is Limine (v8.x binary branch), using the Limine boot
protocol at base revision 3. Limine is third-party and only loads the kernel;
no Limine, Linux or BSD code is part of the kernel.

ADR-002: Only kernel/boot/bootinfo_limine.c includes <limine.h>. The rest of
the kernel uses the neutral <znu/bootinfo.h> interface, so the boot protocol
can change without touching other subsystems.

ADR-003: The kernel is a non-relocatable higher-half ELF64 linked at
0xffffffff80000000 (-mcmodel=kernel), with separate RX / R / RW segments so
W^X can be enforced when ZNU builds its own page tables (Milestone 3/4).

ADR-004: The assembly entry point switches to a 64 KiB kernel-owned stack in
.bss immediately, because Limine's stack is in reclaimable memory.

ADR-005: Kernel code is built without SSE/x87/MMX and without the red zone.

ADR-006: Logging goes through klog sinks (serial, framebuffer). Subsystems
never write to a device directly.

ADR-007: Architecture-specific code lives under kernel/arch/<arch>/ and
kernel/include/arch/<arch>/; userspace will live in a separate top-level
user/ tree with its own build.

ADR-008: Automated boot tests use a separate build (ZNU_TEST=1) that exits
QEMU through isa-debug-exit. Release builds contain no test hooks.

5. How to verify Milestone 1

Prerequisites: gcc and binutils (an x86_64-elf- cross toolchain is preferred; a native x86_64 Linux GCC also works), make, git, xorriso and qemu-system-x86_64.

make test        # headless boot test; must end with "PASS: Milestone 1 boot test"
make run         # interactive BIOS boot; log appears on the terminal and the QEMU window
make run-uefi    # UEFI boot (needs OVMF; override the path with OVMF=...)

The serial log should have this shape (values vary by machine):

ZNU (Zone Is Not Unix) kernel 0.1.0-m1, x86_64

[ INFO] bootloader: Limine 8.x.x
[ INFO] framebuffer: 1280x800, 32 bpp, pitch 5120, at 0xffff8000fd000000
[ INFO] kernel image: 0xffffffff80000000-0xffffffff80016000
...
[ INFO] usable RAM: 501 MiB
[ INFO] ZNU: M1 boot OK

Milestone 1 is complete only when all of these hold:
#	Criterion	How to check
1	The ISO builds from a clean checkout.	make distclean && make
2	BIOS boot reaches the marker.	make test passes
3	UEFI boot reaches the marker.	make run-uefi shows ZNU: M1 boot OK
4	The framebuffer text is legible.	Compare the QEMU window with the serial log
5	It boots on at least one real PC.	Write the ISO to USB with dd if=build/znu.iso of=/dev/sdX bs=4M conv=fsync, Secure Boot off

Likely failure points:

    Limine header names. The code uses the v8.x names in limine.h. If you change LIMINE_BRANCH, request macros may be renamed, and newer releases may not ship limine.h in the binary branch at all.
    Config key. If the Limine menu appears but reports that the kernel path is missing, change kernel_path: to path: in limine.conf.
    Font table. I reproduced the 95 glyphs from the public-domain font from memory. A wrong byte would show as a malformed character, not a crash; diff the table against the upstream font8x8_basic.h.
    Reproducibility. The inputs are deterministic once LIMINE_COMMIT is pinned, but I have not verified that two builds produce a bit-identical ISO.
    Real hardware. Most PCs have no COM1, so the framebuffer is the only output. A framebuffer that is not 32 bpp RGB is rejected and the screen stays blank.

6. Status and next step
Component	Status
Limine integration, ISO build	Implemented, untested
Custom kernel entry and own stack	Implemented, untested
Serial and framebuffer logging, panic	Implemented, untested
Boot-info abstraction, memory-map dump	Implemented, untested
Everything else in the specification	Not started

Once make test passes and you have checked criteria 3 to 5, Milestone 2 follows: the kernel's own GDT and TSS, an IDT with handlers for all 32 exceptions and a register dump on fault, a log ring buffer, and then the interrupt controller and timer. If any step fails, the serial log and the QEMU exit status from make test are what I need to diagnose it.

Drop files or images here to upload
