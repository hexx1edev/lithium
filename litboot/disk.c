#include "disk.h"
#include <stdbool.h>
#include <stddef.h>
#include <Guid/FileInfo.h>
#include <Protocol/SimpleFileSystem.h>

EFI_GUID fs_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;

bool disk_enumerate(EFI_BOOT_SERVICES* bs, disk_t* out) {
    EFI_STATUS status;

    status = bs->LocateHandleBuffer(ByProtocol, &fs_guid, NULL, &out->handle_count, &out->handles);
    if (EFI_ERROR(status))
        return false;
    
    return true;
}

void disk_close(EFI_BOOT_SERVICES* bs, disk_t* disk) {
    if (disk->handles) bs->FreePool(disk->handles);
}

bool disk_search(EFI_BOOT_SERVICES* bs, file_t* out, disk_t* disk, CHAR16* filename) {
    EFI_FILE_PROTOCOL* root = NULL;
    EFI_FILE_PROTOCOL* file = NULL;

    for (UINTN i = 0; i < disk->handle_count; i++) {
        EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* fs;
        if (EFI_ERROR(bs->HandleProtocol(disk->handles[i], &fs_guid, (void**)&fs)))
            continue;

        if (EFI_ERROR(fs->OpenVolume(fs, &root)))
            continue;

        if (!EFI_ERROR(root->Open(root, &file, filename, EFI_FILE_MODE_READ, 0))) {
            EFI_GUID file_info_guid = EFI_FILE_INFO_ID;
            EFI_FILE_INFO* info = NULL;
            UINTN info_size = 0;

            EFI_STATUS status = file->GetInfo(file, &file_info_guid, &info_size, NULL);
            if (status != EFI_BUFFER_TOO_SMALL) {
                return false;
            }

            status = bs->AllocatePool(EfiLoaderData, info_size, (void**)&info);
            if (EFI_ERROR(status)) {
                return false;
            }

            status = file->GetInfo(file, &file_info_guid, &info_size, info);
            if (EFI_ERROR(status)) {
                bs->FreePool(info);
                return false;
            }

            out->size = info->FileSize;
            bs->FreePool(info);
            break;
        }

        file = NULL;
    }

    out->root = root;
    out->file = file;
    out->content = NULL;
    return file != NULL;
}

void disk_close_file(EFI_BOOT_SERVICES* bs, file_t* file) {
    if (file->file) file->file->Close(file->file);
    if (file->root) file->root->Close(file->root);
    if (file->content) bs->FreePool(file->content);
}

bool disk_read_file(EFI_BOOT_SERVICES* bs, file_t* file) {
    EFI_STATUS status;

    status = bs->AllocatePool(EfiLoaderData, file->size + 1, &file->content);
    if (EFI_ERROR(status)) {
        return false;
    }

    UINTN total_read = 0;
    while (total_read < file->size) {
        UINTN chunk = file->size - total_read;
        status = file->file->Read(file->file, &chunk, (UINT8*)file->content + total_read);
        if (EFI_ERROR(status) || chunk == 0) {
            bs->FreePool(file->content);
            return false;
        }
        total_read += chunk;
    }

    ((UINT8*)file->content)[file->size] = '\0';

    return true;
}