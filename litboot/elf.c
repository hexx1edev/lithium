#include "elf.h"
#include <memory.h>
#include <util.h>
#include <stdint.h>
#include <generated/autoconf.h>
#include <string.h>
#include <litboot.h>
#include <mmu.h>

#define EI_NIDENT       16

#define EI_MAG0         0
#define EI_MAG1         1
#define EI_MAG2         2
#define EI_MAG3         3
#define EI_CLASS        4
#define EI_DATA         5
#define EI_VERSION      6
#define EI_OSABI        7
#define EI_ABIVERSION   8

#define ELFMAG0         0x7F
#define ELFMAG1         'E'
#define ELFMAG2         'L'
#define ELFMAG3         'F'

#define SELFMAG         4

#define ELFCLASSNONE    0
#define ELFCLASS32      1
#define ELFCLASS64      2

#define ELFDATANONE     0
#define ELFDATA2LSB     1
#define ELFDATA2MSB     2

#define EV_NONE         0
#define EV_CURRENT      1

#define ET_NONE         0
#define ET_REL          1
#define ET_EXEC         2
#define ET_DYN          3
#define ET_CORE         4

#define EM_NONE         0
#define EM_386          3
#define EM_X86_64       62
#define EM_ARM          40
#define EM_AARCH64      183
#define EM_RISCV        243

#define PT_NULL         0
#define PT_LOAD         1
#define PT_DYNAMIC      2
#define PT_INTERP       3
#define PT_NOTE         4
#define PT_SHLIB        5
#define PT_PHDR         6
#define PT_TLS          7
#define PT_LOOS         0x60000000
#define PT_HIOS         0x6FFFFFFF
#define PT_LOPROC       0x70000000
#define PT_HIPROC       0x7FFFFFFF

#define PF_X            0x1
#define PF_W            0x2
#define PF_R            0x4

#define SHT_NULL        0
#define SHT_PROGBITS    1
#define SHT_SYMTAB      2
#define SHT_STRTAB      3
#define SHT_RELA        4
#define SHT_HASH        5
#define SHT_DYNAMIC     6
#define SHT_NOTE        7
#define SHT_NOBITS      8
#define SHT_REL         9
#define SHT_DYNSYM      11

#define SHF_ALLOC       0x2

#define PAGE_SIZE 4096

typedef struct {
    unsigned char e_ident[16];

    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;

    uint64_t e_entry;
    uint64_t e_phoff;
    uint64_t e_shoff;

    uint32_t e_flags;

    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;

    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} Elf64_Ehdr;

typedef struct {
    uint32_t p_type;
    uint32_t p_flags;

    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;

    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
} Elf64_Phdr;

typedef struct {
    uint32_t sh_name;      // Offset of section name in string table
    uint32_t sh_type;
    uint64_t sh_flags;
    uint64_t sh_addr;
    uint64_t sh_offset;
    uint64_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint64_t sh_addralign;
    uint64_t sh_entsize;
} Elf64_Shdr;

bool elf_load_kernel(EFI_BOOT_SERVICES* bs, EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, void* data, size_t size, LitbootHeader** lb) {
    Elf64_Ehdr* hdr = (Elf64_Ehdr*) data;
    if (memcmp(hdr, "\x7f" "ELF", 4) != 0) {
        efi_eprintf(console, "elf: invalid ELF header magic!\r\n");
        return false;
    }

    if (hdr->e_ident[EI_CLASS] != ELFCLASS64) {
        efi_eprintf(console, "elf: not a 64-bit executable!\r\n");
        return false;
    }

    if (hdr->e_ident[EI_DATA] != ELFDATA2LSB) {
        efi_eprintf(console, "elf: not a little-endian executable!\r\n");
        return false;
    }

    if (hdr->e_ident[EI_VERSION] != EV_CURRENT) {
        efi_eprintf(console, "elf: invalid ELF version!\r\n");
        return false;
    }

    if (hdr->e_type != ET_EXEC) {
        efi_eprintf(console, "elf: not an executable!\r\n");
        return false;
    }

#ifdef CONFIG_ARCH_X86_64
    if (hdr->e_machine != EM_X86_64) {
        efi_eprintf(console, "elf: not a x86_64 executable!\r\n");
        return false;
    }
#endif

    if (hdr->e_version != EV_CURRENT) {
        efi_eprintf(console, "elf: invalid ELF version!\r\n");
        return false;
    }

    if (hdr->e_ehsize != sizeof(Elf64_Ehdr)) {
        efi_eprintf(console, "elf: invalid ELF header size!\r\n");
        return false;
    }

    if (hdr->e_phentsize != sizeof(Elf64_Phdr)) {
        efi_eprintf(console, "elf: invalid program header size!\r\n");
        return false;
    }

    if ((uint64_t)hdr->e_phnum > (size - hdr->e_phoff) / hdr->e_phentsize) {
        efi_eprintf(console, "elf: invalid program header offset!\r\n");
        return false;
    }

    Elf64_Phdr* phdrs = (Elf64_Phdr*)((uintptr_t)data + hdr->e_phoff);
    Elf64_Shdr* shdrs = (Elf64_Shdr*)((uintptr_t)data + hdr->e_shoff);

    Elf64_Shdr* shstr = &shdrs[hdr->e_shstrndx];

    const char* shstrtab = (const char*)((uintptr_t)data + shstr->sh_offset);

    bool litbootPassed = false;
    uintptr_t litboot_segment = 0;
    uintptr_t litboot_offset = 0;

    // Validate ELF image and litboot section
    for (uint16_t i = 0; i < hdr->e_phnum; i++) {
        Elf64_Phdr* phdr = &phdrs[i];

        if (phdr->p_type != PT_LOAD)
            continue;

        if (phdr->p_memsz == 0)
            continue;

        if (phdr->p_filesz > phdr->p_memsz) {
            efi_eprintf(console, "elf: segment file size is larger than memory size\r\n");
            return false;
        }

        if (phdr->p_offset > size || phdr->p_filesz > size - phdr->p_offset) {
            efi_eprintf(console, "elf: segment is outside of ELF size\r\n");
            return false;
        }

        if (phdr->p_paddr > UINT64_MAX - phdr->p_memsz) {
            efi_eprintf(console, "elf: invalid load address\r\n");
            return false;
        }

        for (uint16_t j = 0; j < hdr->e_shnum; j++) {
            Elf64_Shdr* shdr = &shdrs[j];

            if (!(shdr->sh_flags & SHF_ALLOC))
                continue;

            if (shdr->sh_size == 0)
                continue;

            // Check whether section belongs to this segment
            if (shdr->sh_addr >= phdr->p_vaddr &&
                shdr->sh_addr - phdr->p_vaddr <= phdr->p_memsz &&
                shdr->sh_size <= phdr->p_memsz -
                    (shdr->sh_addr - phdr->p_vaddr)) {

                const char* name = shstrtab + shdr->sh_name;

                if (strcmp(name, ".litboot") != 0)
                    continue;

                if (litbootPassed) {
                    efi_eprintf(console, "litboot: duplicate .litboot section!\r\n");
                    return false;
                }

                efi_printf(console, "litboot: .litboot section found\r\n");

                if (shdr->sh_size != sizeof(LitbootHeader)) {
                    efi_eprintf(console, "litboot: invalid section size: expected=%d size=%d\r\n", sizeof(LitbootHeader), shdr->sh_size);
                    return false;
                }

                LitbootHeader* header = (LitbootHeader*)((uintptr_t)data + shdr->sh_offset);

                if (memcmp(header->magic, "LITBOOT ", 8) != 0) {
                    efi_eprintf(console, "litboot: invalid header magic!\r\n");
                    return false;
                }

                efi_printf(console, "litboot: header version: v%d\r\n", header->version);
                efi_printf(console, "litboot: bootloader protocol version: v%d\r\n", LITBOOT_VERSION);

                if (header->version > LITBOOT_VERSION) {
                    efi_eprintf(console, "litboot: header version is larger than v%d\r\n", LITBOOT_VERSION);
                    return false;
                }

                litboot_segment = phdr->p_vaddr;
                litboot_offset = shdr->sh_addr - phdr->p_vaddr;

                litbootPassed = true;
            }
        }
    }

    if (!litbootPassed) {
        efi_eprintf(console, "litboot: not a litboot image!\r\n");
        return false;
    }

    // Load kernel
    for (uint16_t i = 0; i < hdr->e_phnum; i++) {
        Elf64_Phdr* phdr = &phdrs[i];

        if (phdr->p_type != PT_LOAD)
            continue;

        if (phdr->p_memsz == 0)
            continue;

        UINTN offset = phdr->p_vaddr & (PAGE_SIZE - 1);

        UINTN pages = (offset + phdr->p_memsz + PAGE_SIZE - 1) / PAGE_SIZE;

        EFI_PHYSICAL_ADDRESS address = 0;

        // Allocate physical memory
        EFI_STATUS status = bs->AllocatePages(
            AllocateAnyPages,
            EfiLoaderData,
            pages,
            &address
        );

        if (EFI_ERROR(status)) {
            efi_eprintf(console, "elf: failed to allocate %llu bytes for segment\r\n", pages * PAGE_SIZE);
            return false;
        }

        void* destination = (void*)(uintptr_t)address;

        efi_printf(console, "elf: loading PT_LOAD: pa=0x%llx va=0x%llx\r\n", address, phdr->p_vaddr);
        memset(destination, 0, pages * PAGE_SIZE);

        memcpy(
            (uint8_t*)destination + offset,
            (uint8_t*)data + phdr->p_offset,
            phdr->p_filesz
        );

        bool read = (phdr->p_flags & PF_R) != 0;
        bool write = (phdr->p_flags & PF_W) != 0;
        bool execute = (phdr->p_flags & PF_X) != 0;

        uintptr_t virt_base = (uintptr_t)(phdr->p_vaddr & ~(uint64_t)(PAGE_SIZE - 1));
        uintptr_t phys_base = (uintptr_t)address;

        if (!mmu_map_range(
            console,
            bs,
            phys_base,
            virt_base + offset,
            phdr->p_memsz,
            read,
            write,
            execute,
            true
        )) {
            efi_eprintf(console, "elf: failed to map PT_LOAD segment in memory\r\n");
            return false;
        }

        if (phdr->p_vaddr == litboot_segment) {
            *lb = (LitbootHeader*)(phys_base + litboot_offset);
        }
    }

    return true;
}