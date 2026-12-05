#pragma once

#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>
#include <ProcessorBind.h>
#include <Uefi/UefiBaseType.h>
#include <Uefi/UefiSpec.h>
#include <Guid/FileInfo.h>
#include <stdbool.h>

typedef struct {
    EFI_HANDLE* handles;
    UINTN handle_count;
} disk_t;

typedef struct {
    EFI_FILE_PROTOCOL* root;
    EFI_FILE_PROTOCOL* file;
    UINTN size;
    void* content;
} file_t;

bool disk_enumerate(EFI_BOOT_SERVICES* bs, disk_t* out);
void disk_close(EFI_BOOT_SERVICES* bs, disk_t* disk);
bool disk_search(EFI_BOOT_SERVICES* bs, file_t* out, disk_t* disk, CHAR16* filename);
void disk_close_file(EFI_BOOT_SERVICES* bs, file_t* file);
bool disk_read_file(EFI_BOOT_SERVICES* bs, file_t* file);