#include <stdint.h>
#include <printf.h>
#include <uart.h>
#include <pci.h>

#define VERSION "v1.0-dev"

void litboot_main(uint32_t hart, const void* fdt) {
    (void) hart;

    printf_set_callback(uart_putc);
    
    printf("\n");
    printf("litboot %s riscv64\n\n", VERSION);

    if (!pci_init(fdt)) {
        printf("cannot continue\n");
        goto halt;
    }

    pci_enumerate();

halt:
    return;
}
