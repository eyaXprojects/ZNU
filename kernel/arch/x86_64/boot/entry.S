/*
 * ZNU kernel entry point.
 * Limine enters here in 64-bit long mode with paging on and interrupts off.
 * We switch to a kernel-owned stack at once: Limine's stack lives in
 * bootloader-reclaimable memory, which the PMM will later reuse.
 */
    .section .bss
    .balign 16
boot_stack_bottom:
    .skip 65536
boot_stack_top:

    .section .text
    .global _start
    .type _start, @function
_start:
    cli
    cld
    leaq boot_stack_top(%rip), %rsp
    xorl %ebp, %ebp              /* terminate frame-pointer chain */
    call kmain
1:  cli                          /* kmain never returns; be safe anyway */
    hlt
    jmp 1b
    .size _start, . - _start

    .section .note.GNU-stack, "", @progbits
