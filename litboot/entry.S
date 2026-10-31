.section .text.entry
.global _start

_start:
    /* OpenSBI enters in S-mode with a0 = hart ID, a1 = FDT address. */
    csrw sie, zero
    csrci sstatus, 2

    la sp, __stack_top
    call litboot_main

halt:
    wfi
    j halt