#include "pci.h"
#include <printf.h>
#include <libfdt.h>
#include <stdbool.h>
#include <stdint.h>

static uint64_t pci_addr;

bool pci_init(const void* fdt) {
    printf("[pci] searching for PCI bus in FDT\n");

    int node = fdt_node_offset_by_compatible(fdt, -1, "pci-host-ecam-generic");

    if (node < 0) {
        printf("[pci] PCI bus is not found in FDT\n");
        return false;
    }

    int len;
    const fdt32_t* reg = fdt_getprop(fdt, node, "reg", &len);

    if (!reg || len < 16) {
        printf("[pci] invalid FDT entry\n");
        return false;
    }

    uint64_t ecam_base = ((uint64_t)fdt32_to_cpu(reg[0]) << 32) | fdt32_to_cpu(reg[1]);
    
    pci_addr = ecam_base;

    printf("[pci] found PCI ECAM at 0x%llx\n", ecam_base);

    return true;
}

void pci_enumerate() {
    printf("[pci] enumerating devices\n");

    for (uint32_t bus = 0; bus < 256; bus++) {
        for (uint32_t dev = 0; dev < 256; dev++) {
            for (uint32_t func = 0; func < 8; func++) {
                uint64_t addr = pci_addr + (bus << 20) + (dev << 15) + (func << 12);

                volatile uint32_t* config = (volatile uint32_t*) addr;

                uint32_t id = config[0];
                uint16_t vendor = id & 0xFFFF;
                uint16_t device = id >> 16;

                uint32_t class_reg = config[2];

                uint8_t prog_if  = (class_reg >> 8) & 0xFF;
                uint8_t subclass = (class_reg >> 16) & 0xFF;
                uint8_t class_id = (class_reg >> 24) & 0xFF;

                if (vendor == 0xFFFF)
                    continue;

                printf(
                    "[pci] %02x:%02x.%x vendor=%04x device=%04x class=%02x subclass=%02x prog_if=%02x\n",
                    bus, dev, func, vendor, device, class_id, subclass, prog_if
                );
            }
        }
    }
}