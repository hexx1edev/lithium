#pragma once

#include <stdbool.h>

bool pci_init(const void* fdt);
void pci_enumerate();