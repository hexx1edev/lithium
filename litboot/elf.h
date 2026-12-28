#pragma once

#include <Uefi.h>
#include <stdbool.h>
#include <stddef.h>
#include <litboot.h>

bool elf_load_kernel(EFI_BOOT_SERVICES* bs, EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, void* data, size_t size, LitbootHeader** lb);