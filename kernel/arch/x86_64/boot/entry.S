.intel_syntax noprefix
.global _start

.extern __stack_bottom
.extern __stack_top
.extern kentry

_start:
    lea rsp, [rip + __stack_top]
    and rsp, -16

    call kentry

.hang:
    cli
    hlt
    jmp .hang