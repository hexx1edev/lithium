#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <Uefi.h>

bool mmu_map(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, EFI_BOOT_SERVICES* bs, uintptr_t phys, uintptr_t virt, bool read, bool write, bool execute, bool verbose);
bool mmu_map_range(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, EFI_BOOT_SERVICES* bs, uintptr_t phys, uintptr_t virt, uintptr_t size, bool read, bool write, bool execute, bool verbose);
void mmu_switch_mappings();