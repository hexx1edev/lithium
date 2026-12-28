#include <Uefi.h>
#include <disk.h>
#include <util.h>
#include <config.h>
#include <memory.h>
#include <string.h>
#include <elf.h>
#include <mmu.h>
#include <litboot.h>
#include <boottags.h>
#include <framebuffer.h>

#define PAGE_SIZE 4096

__attribute__((noreturn))
static void enter_kernel(uint64_t entry) {
    __asm__ volatile (
        "cli\n\t"
        "jmp *%0\n\t"
        :
        : "r"(entry)
        : "memory"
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

    LitbootHeader* hdr;

    if (!elf_load_kernel(bs, console, kernel_file.content, kernel_file.size, &hdr)) {
        efi_eprintf(console, "boot: failed to load kernel executable!\r\n", config.kernel_path);
        goto halt;
    }

    disk_close_file(bs, &config_file);
    disk_close_file(bs, &kernel_file);
    disk_close(bs, &disk);

    efi_printf(console, "boot: mapping bootloader code before jump\r\n");

    EFI_MEMORY_DESCRIPTOR* memory_map = NULL;

    UINTN memory_map_size = 0;
    UINTN memory_map_capacity = 0;

    UINTN map_key = 0;
    UINTN descriptor_size = 0;
    UINT32 descriptor_version = 0;

    EFI_STATUS status = bs->GetMemoryMap(
        &memory_map_size,
        NULL,
        &map_key,
        &descriptor_size,
        &descriptor_version
    );

    if (status != EFI_BUFFER_TOO_SMALL) {
        efi_eprintf(console, "boot: failed to get memory map\r\n");
        goto halt;
    }

    // Reserve extra space for descriptors created by page-table allocations.
    memory_map_capacity = memory_map_size + 64 * descriptor_size;

    status = bs->AllocatePool(
        EfiLoaderData,
        memory_map_capacity,
        (void**)&memory_map
    );

    if (EFI_ERROR(status)) {
        efi_eprintf(console, "boot: failed to get memory map\r\n");
        goto halt;
    }

    // Retrieve initial map.
    memory_map_size = memory_map_capacity;

    status = bs->GetMemoryMap(
        &memory_map_size,
        memory_map,
        &map_key,
        &descriptor_size,
        &descriptor_version
    );

    if (EFI_ERROR(status)) {
        efi_eprintf(console, "boot: failed to get memory map\r\n");
        bs->FreePool(memory_map);
        goto halt;
    }

    EFI_MEMORY_DESCRIPTOR* desc = memory_map;

    for (UINTN i = 0;
        i < memory_map_size / descriptor_size;
        i++) {

        if (desc->Type == EfiLoaderCode ||
            desc->Type == EfiLoaderData ||
            desc->Type == EfiBootServicesCode ||
            desc->Type == EfiBootServicesData) {

            uintptr_t start = desc->PhysicalStart;
            uintptr_t size = desc->NumberOfPages * PAGE_SIZE;

            if (!mmu_map_range(
                console, bs,
                start, start,
                size,
                true, true, true,
                true
            )) {
                goto halt;
            }
        }

        desc = (EFI_MEMORY_DESCRIPTOR*)
            ((uint8_t*)desc + descriptor_size);
    }

    efi_printf(console, "boot: discovering hardware and setting up boot tags\r\n");

    framebuffer_discover(console, bs);

    hdr->first_tag = get_first_boot_tag();

    efi_printf(console, "Kernel load done! Goodbye!\r\n");

    memory_map_size = memory_map_capacity;

    status = bs->GetMemoryMap(
        &memory_map_size,
        memory_map,
        &map_key,
        &descriptor_size,
        &descriptor_version
    );

    if (EFI_ERROR(status)) {
        efi_eprintf(console, "boot: failed to get memory map\r\n");
        bs->FreePool(memory_map);
        goto halt;
    }

    if (EFI_ERROR(bs->ExitBootServices(image_handle, map_key))) {
        efi_eprintf(console, "boot: failed to exit boot services\r\n");
        goto halt;
    }

    mmu_switch_mappings();
    enter_kernel(LITBOOT_LOAD_ADDR);

halt:
    for (;;) {}
    return EFI_SUCCESS;
}