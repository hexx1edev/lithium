#include "main.h"
#include <stdint.h>
#include <hal/hal.h>
#include <hal/debug.h>
#include <printf.h>
#include <boot/header.h>

void kmain() {
    printf_set_callback(hal_debug_putc);

    printf("Hello, kernel!\n");
    printf("tag: %llx\r\n", (uintptr_t)litboot_header.first_tag);

    hal_halt();
}