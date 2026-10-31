#include "nvme.h"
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

    printf("searching for NVMe PCI device\n");

    PciDevice dev;
    if (!pci_find(1, 8, 2, &dev)) {
        printf("cannot continue\n");
        goto halt;
    }

    NVMeController nvme;
    if (!nvme_init(&dev, &nvme)) {
        printf("cannot continue\n");
        goto halt;
    }

halt:
    return;
}
