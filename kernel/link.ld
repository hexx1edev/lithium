OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_start)

KERNEL_BASE = 0xFFFFFFFF80000000;

PHDRS
{
    litboot PT_LOAD FLAGS((1 << 2));            /* PF_R */
    text    PT_LOAD FLAGS((1 << 2) | (1 << 0)); /* PF_R | PF_X */
    rodata  PT_LOAD FLAGS((1 << 2));            /* PF_R */
    data    PT_LOAD FLAGS((1 << 2) | (1 << 1)); /* PF_R | PF_W */
}

SECTIONS
{
    . = KERNEL_BASE;

    .litboot : ALIGN(4K) {
        KEEP(*(.litboot))
    } :litboot

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .text : ALIGN(4K) {
        *(.text .text.*)
    } :text

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .rodata : ALIGN(4K) {
        *(.rodata .rodata.*)
    } :rodata

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .data : ALIGN(4K) {
        *(.data .data.*)
    } :data

    .bss : ALIGN(4K) {
        *(COMMON)
        *(.bss .bss.*)
    } :data

    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
        *(.comment)
    }

    __stack_bottom = .;
    . += 32M;
    __stack_top = .;
}