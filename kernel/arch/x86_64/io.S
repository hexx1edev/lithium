.intel_syntax noprefix

.global x86_outb
x86_outb:
    mov dx, di
    mov al, sil
    out dx, al
    ret

.global x86_inb
x86_inb:
    mov dx, di
    xor rax, rax
    in al, dx
    ret