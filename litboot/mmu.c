#include "mmu.h"
#include <stdint.h>
#include <generated/autoconf.h>
#include <Uefi.h>
#include <util.h>
#include <memory.h>

#define PAGE_SIZE 4096
#define ALIGN_DOWN(addr) ((addr) & ~((PAGE_SIZE) - 1))
#define ALIGN_UP(addr) (((addr) + (PAGE_SIZE) - 1) & ~((PAGE_SIZE) - 1))

#ifdef CONFIG_ARCH_X86_64

#define PML4_INDEX(va) (((va) >> 39) & 0x1FF)
#define PDPT_INDEX(va) (((va) >> 30) & 0x1FF)
#define PD_INDEX(va)   (((va) >> 21) & 0x1FF)
#define PT_INDEX(va)   (((va) >> 12) & 0x1FF)

#define PTE_PRESENT  (1ULL << 0)
#define PTE_WRITABLE (1ULL << 1)
#define PTE_USER     (1ULL << 2)
#define PTE_HUGE     (1ULL << 7)
#define PTE_NX       (1ULL << 63)

#define PTE_ADDR_MASK 0x000FFFFFFFFFF000ULL

static EFI_PHYSICAL_ADDRESS pml4_phys = 0;

bool mmu_map(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console,
    EFI_BOOT_SERVICES* bs,
    uintptr_t phys,
    uintptr_t virt,
    bool read,
    bool write,
    bool execute,
    bool verbose
) {
    phys = ALIGN_DOWN(phys);
    virt = ALIGN_DOWN(virt);

    if (!pml4_phys) {
        efi_printf(console, "mmu: allocating page for pml4\r\n");
        EFI_STATUS status = bs->AllocatePages(
            AllocateAnyPages,
            EfiLoaderData,
            1,
            &pml4_phys
        );

        if (EFI_ERROR(status))
            return false;

        memset((void*)pml4_phys, 0, PAGE_SIZE);
    }
    
    uint64_t* pml4 = (uint64_t*)pml4_phys;
    uint64_t pml4_entry = pml4[PML4_INDEX(virt)];

    EFI_PHYSICAL_ADDRESS pdpt_phys;

    if (!(pml4_entry & PTE_PRESENT)) {
        efi_printf(console, "mmu: allocating page for pdpt %d\r\n", PML4_INDEX(virt));

        EFI_STATUS status = bs->AllocatePages(
            AllocateAnyPages,
            EfiLoaderData,
            1,
            &pdpt_phys
        );

        if (EFI_ERROR(status))
            return false;

        memset((void*)pdpt_phys, 0, PAGE_SIZE);

        pml4[PML4_INDEX(virt)] = (pdpt_phys & PTE_ADDR_MASK) | PTE_PRESENT | PTE_WRITABLE;
    } else {
        pdpt_phys = pml4_entry & PTE_ADDR_MASK;
    }

    uint64_t* pdpt = (uint64_t*)pdpt_phys;
    uint64_t pdpt_entry = pdpt[PDPT_INDEX(virt)];

    EFI_PHYSICAL_ADDRESS pd_phys;
    
    if (!(pdpt_entry & PTE_PRESENT)) {
        efi_printf(console, "mmu: allocating page for pd %d\r\n", PDPT_INDEX(virt));

        EFI_STATUS status = bs->AllocatePages(
            AllocateAnyPages,
            EfiLoaderData,
            1,
            &pd_phys
        );

        if (EFI_ERROR(status))
            return false;

        memset((void*)pd_phys, 0, PAGE_SIZE);

        pdpt[PDPT_INDEX(virt)] = (pd_phys & PTE_ADDR_MASK) | PTE_PRESENT | PTE_WRITABLE;
    } else {
        pd_phys = pdpt_entry & PTE_ADDR_MASK;
    }

    uint64_t* pd = (uint64_t*)pd_phys;
    uint64_t pd_entry = pd[PD_INDEX(virt)];

    EFI_PHYSICAL_ADDRESS pt_phys;
    
    if (!(pd_entry & PTE_PRESENT)) {
        efi_printf(console, "mmu: allocating page for pt %d\r\n", PD_INDEX(virt));

        EFI_STATUS status = bs->AllocatePages(
            AllocateAnyPages,
            EfiLoaderData,
            1,
            &pt_phys
        );

        if (EFI_ERROR(status))
            return false;

        memset((void*)pt_phys, 0, PAGE_SIZE);

        pd[PD_INDEX(virt)] = (pt_phys & PTE_ADDR_MASK) | PTE_PRESENT | PTE_WRITABLE;
    } else {
        pt_phys = pd_entry & PTE_ADDR_MASK;
    }

    uint64_t* pt = (uint64_t*)pt_phys;
    uint64_t pt_entry = 0;

    if (write)
        pt_entry |= PTE_WRITABLE;
    
    if (!execute)
        pt_entry |= PTE_NX;

    // Skip read because on x86_64 we can't make page unreadable

    pt_entry |= PTE_PRESENT;
    pt_entry |= (phys & PTE_ADDR_MASK);

    pt[PT_INDEX(virt)] = pt_entry;

    if (verbose)
        efi_printf(console, "mmu: mapped va=0x%llx to pa=0x%llx as %c%c%c\r\n", virt, phys,
            read ? 'r' : '-',
            write ? 'w' : '-',
            execute ? 'x' : '-'
        );

    return true;
}

bool mmu_map_range(
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console,
    EFI_BOOT_SERVICES* bs,
    uintptr_t phys,
    uintptr_t virt,
    uintptr_t size,
    bool read,
    bool write,
    bool execute,
    bool verbose
) {
    if (size == 0)
        return true;

    if ((phys & (PAGE_SIZE - 1)) != (virt & (PAGE_SIZE - 1)))
        return false;

    uintptr_t offset = phys & (PAGE_SIZE - 1);

    if (size > UINTPTR_MAX - offset)
        return false;

    uintptr_t length = size + offset;

    if (length > UINTPTR_MAX - (PAGE_SIZE - 1))
        return false;

    uintptr_t pages = ALIGN_UP(length) / PAGE_SIZE;

    phys = ALIGN_DOWN(phys);
    virt = ALIGN_DOWN(virt);

    for (uintptr_t i = 0; i < pages; i++) {
        if (!mmu_map(
            console, bs,
            phys + i * PAGE_SIZE,
            virt + i * PAGE_SIZE,
            read, write, execute,
            false
        ))
            return false;
    }

    efi_printf(console, "mmu: mapped range va=0x%llx size=%llu to pa=%llx as %c%c%c\r\n", virt, size, phys,
        read ? 'r' : '-',
        write ? 'w' : '-',
        execute ? 'x' : '-'
    );

    return true;
}

void mmu_switch_mappings() {
    __asm__ volatile (
        "mov %0, %%cr3"
        :
        : "r"(pml4_phys)
        : "memory"
    );
}

#else
    #error "Unimplemented bootloader architecture."
#endif
