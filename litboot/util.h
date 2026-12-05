#pragma once

#include <Uefi.h>

void efi_printf(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, const char* fmt, ...);
void efi_eprintf(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, const char* fmt, ...);
void cstr_to_wstr(const char* src, CHAR16* dst, UINTN dst_len);