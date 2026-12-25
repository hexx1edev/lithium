#include <Uefi.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>
#include <disk.h>
#include <util.h>
#include <config.h>
#include <memory.h>
#include <string.h>
#include <elf.h>

__attribute__((noreturn))
static void enter_kernel(uint64_t cr3, uint64_t entry, uint64_t stack_top, void *boot_info) {
    __asm__ volatile (
        "cli\n\t"
        "mov %0, %%cr3\n\t"
        "mov %1, %%rsp\n\t"
        "xor %%rbp, %%rbp\n\t"
        "mov %2, %%rdi\n\t"
        "jmp *%3\n\t"
        :
        : "r"(cr3), "r"(stack_top), "r"(boot_info), "r"(entry)
        : "rdi", "rbp", "memory"
    );
    __builtin_unreachable();
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE* system_table) {
    (void) image_handle;

    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console = system_table->ConOut;

    efi_printf(console, "Welcome to litboot!\r\n");

    EFI_BOOT_SERVICES* bs = system_table->BootServices;

    disk_t disk;
    if (!disk_enumerate(bs, &disk)) {
        efi_eprintf(console, "disk: failed to enumerate disk handles!\r\n");
        goto halt;
    }

    efi_printf(console, "disk: reading bootloader configuration\r\n");

    file_t config_file;
    if (!disk_search(bs, &config_file, &disk, L"\\boot\\litboot.conf")) {
        efi_eprintf(console, "disk: bootloader configuration not found!\r\n");
        goto halt;
    }

    if (!disk_read_file(bs, &config_file)) {
        efi_eprintf(console, "disk: failed to read bootloader configuration!\r\n");
        goto halt;
    }

    ((UINT8*)config_file.content)[config_file.size] = '\0';

    config_t config;
    if (!config_parse(&config, config_file.content, console)) {
        efi_eprintf(console, "config: failed to parse bootloader configuration!\r\n");
        goto halt;
    }

    if (config.kernel_path[0] == '\0') {
        efi_eprintf(console, "config: kernel path is not specified!\r\n");
        goto halt;
    }

    efi_printf(console, "config: kernel path: %s\r\n", config.kernel_path);

    // Config is UTF-8 encoded, to read file we need to convert UTF-8 to wide string
    CHAR16 kernel_path[512];
    cstr_to_wstr(config.kernel_path, kernel_path, 512);

    // Replace / with \ because UEFI uses backslashes
    for (size_t i = 0; i < strlen(config.kernel_path); i++) {
        if (kernel_path[i] == L'/')
            kernel_path[i] = L'\\';
    }

    file_t kernel_file;
    if (!disk_search(bs, &kernel_file, &disk, kernel_path)) {
        efi_eprintf(console, "disk: failed to find %s!\r\n", config.kernel_path);
        goto halt;
    }

    if (!disk_read_file(bs, &kernel_file)) {
        efi_eprintf(console, "disk: failed to read %s!\r\n", config.kernel_path);
        goto halt;
    }

    if (!elf_load_kernel(bs, console, kernel_file.content, kernel_file.size)) {
        efi_eprintf(console, "boot: failed to load kernel executable!\r\n", config.kernel_path);
        goto halt;
    }

    disk_close_file(bs, &config_file);
    disk_close_file(bs, &kernel_file);
    disk_close(bs, &disk);

    efi_printf(console, "Kernel load done! Goodbye!\r\n");

halt:
    for (;;) {}
    return EFI_SUCCESS;
}