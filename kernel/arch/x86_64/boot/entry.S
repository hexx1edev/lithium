.intel_syntax noprefix
.global _start

.section .text.entry

.extern __stack_bottom
.extern __stack_top
.extern kentry

_start:
    lea rsp, [rip + __stack_top]
    and rsp, -16

    mov al, 'A'
    out 0xE9, al

    call kentry

.hang:
    cli
    hlt
    jmp .hang