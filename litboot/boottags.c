#include "boottags.h"
#include <mmu.h>
#include <stdbool.h>
#include <stdint.h>
#include <util.h>
#include <memory.h>

static EFI_PHYSICAL_ADDRESS boottag_phys = 0;
static LitbootTag* last = 0;

bool add_boot_tag(EFI_BOOT_SERVICES* bs, EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, LitbootTag* tag) {
    if (!boottag_phys) {
        EFI_STATUS status = bs->AllocatePages(
            AllocateAnyPages,
            EfiLoaderData,
            1,
            &boottag_phys
        );

        if (EFI_ERROR(status)) {
            efi_eprintf(console, "boot-tags: failed to allocate memory for boot tags\r\n");
            return false;
        }
        mmu_map(console, bs, boottag_phys, boottag_phys, true, true, false, true);
    }

    if (tag->size == 0 || tag->size < sizeof(LitbootTag)) {
        efi_eprintf(console, "boot-tags: invalid tag size: %llu bytes\r\n", tag->size);
        return false;
    }

    if (!last) {
        last = (LitbootTag*)boottag_phys;
        memcpy(last, tag, tag->size);
        last->next = 0;
    } else {
        uintptr_t next = (uintptr_t)last + last->size;
        memcpy((void*)next, tag, tag->size);
        last->next = (void*)next;
        last = (LitbootTag*)next;
    }

    efi_printf(console, "boot-tags: added boot tag: type=%d size=%llu\r\n", tag->type, tag->size);

    return true;
}

void* get_first_boot_tag() {
    return (void*)boottag_phys;
}