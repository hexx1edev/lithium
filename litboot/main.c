#include <Uefi.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE* system_table) {
    (void) image_handle;

    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console = system_table->ConOut;

    console->ClearScreen(console);
    console->OutputString(console, L"Welcome to litboot!\r\n");

    EFI_BOOT_SERVICES* bs = system_table->BootServices;

    EFI_GUID loaded_image_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_GUID filesystem_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;

    EFI_LOADED_IMAGE_PROTOCOL* loaded_image;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* filesystem;
    EFI_FILE_PROTOCOL* root;

    EFI_STATUS status;

    status = bs->HandleProtocol(image_handle, &loaded_image_guid, (void**)&loaded_image);
    if (EFI_ERROR(status)) {
        console->OutputString(console, L"Failed to open image\r\n");
        goto halt;
    }

    status = bs->HandleProtocol(loaded_image->DeviceHandle, &filesystem_guid, (void**)&filesystem);
    if (EFI_ERROR(status)) {
        console->OutputString(console, L"Failed to open filesystem\r\n");
        goto halt;
    }

    status = filesystem->OpenVolume(filesystem, &root);
    if (EFI_ERROR(status)) {
        console->OutputString(console, L"Failed to open volume\r\n");
        goto halt;
    }

    EFI_FILE_PROTOCOL* file;

    status = root->Open(root, &file, L"\\message.txt", EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR(status)) {
        console->OutputString(console, L"Failed to open message.txt\r\n");
        root->Close(root);
        goto halt;
    }

    for (;;) {
        CHAR8 buffer[256];
        CHAR16 text[512];
        UINTN size = sizeof(buffer);

        status = file->Read(file, &size, buffer);
        if (EFI_ERROR(status) || size == 0) {
            console->OutputString(console, L"Failed to read message.txt\r\n");
            root->Close(root);
            goto halt;
        }

        UINTN length = 0;

        for (UINTN i = 0; i < size; i++) {
            if (buffer[i] == '\n')
                text[length++] = L'\r';
            
            if (buffer[i] != '\r')
                text[length++] = (CHAR16)(UINT8)buffer[i];
        }

        text[length] = L'\0';

        console->OutputString(console, text);
        break;
    }

    file->Close(file);
    root->Close(root);

halt:
    for (;;) {}
    return EFI_SUCCESS;
}