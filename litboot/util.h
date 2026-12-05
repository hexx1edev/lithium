#pragma once

#include <Uefi.h>

void efi_printf(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, const char* fmt, ...);