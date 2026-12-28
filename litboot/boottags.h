#pragma once

#include <litboot.h>
#include <stdbool.h>
#include <Uefi.h>

bool add_boot_tag(EFI_BOOT_SERVICES* bs, EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, LitbootTag* tag);
void* get_first_boot_tag();