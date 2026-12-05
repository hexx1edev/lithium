#include <Uefi.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>
#include <disk.h>
#include <util.h>
#include <config.h>
#include <memory.h>

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE* system_table) {
    (void) image_handle;

    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console = system_table->ConOut;

    console->ClearScreen(console);
    efi_printf(console, "Welcome to litboot!\r\n");

    EFI_BOOT_SERVICES* bs = system_table->BootServices;

    disk_t disk;
    if (!disk_enumerate(bs, &disk)) {
        efi_printf(console, "Failed to enumerate disk handles!\r\n");
        goto halt;
    }

    file_t file;
    if (!disk_search(bs, &file, &disk, L"\\boot\\litboot.conf")) {
        efi_printf(console, "Bootloader configuration not found!\r\n");
        goto halt;
    }

    if (!disk_read_file(bs, &file)) {
        efi_printf(console, "Failed to read bootloader configuration!\r\n");
        goto halt;
    }

    ((UINT8*)file.content)[file.size] = '\0';

    config_t config;
    if (!config_parse(&config, file.content, console)) {
        efi_printf(console, "Failed to parse bootloader configuration!\r\n");
        goto halt;
    }

    char kernel_path[512];
    memcpy(kernel_path, config.kernel_path, config.kernel_path_len);
    kernel_path[config.kernel_path_len] = '\0';

    efi_printf(console, "config: kernel path: %s", kernel_path);

    disk_close_file(bs, &file);
    disk_close(bs, &disk);

halt:
    for (;;) {}
    return EFI_SUCCESS;
}