#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t bus;
    uint8_t device;
    uint8_t function;

    uint16_t vendor_id;
    uint16_t device_id;

    uint8_t class_code;
    uint8_t subclass;
    uint8_t prog_if;

    uint64_t bar0;
} PciDevice;

bool pci_init(const void* fdt);
void pci_enumerate();
bool pci_find(uint8_t class, uint8_t subclass, uint8_t prog_if, PciDevice* out);