#include <hal/debug.h>
#include <arch/x86_64/io.h>

void hal_debug_putc(char c) {
    x86_outb(0xE9, c);
}