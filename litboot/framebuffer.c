#include "framebuffer.h"
#include <boottags.h>
#include <stddef.h>
#include <util.h>
#include <Protocol/GraphicsOutput.h>
#include <litboot.h>

EFI_GUID gop_guid = { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } };

void framebuffer_discover(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console, EFI_BOOT_SERVICES* bs) {
    EFI_GRAPHICS_OUTPUT_PROTOCOL* gop = NULL;

    EFI_STATUS status = bs->LocateProtocol(
        &gop_guid,
        NULL,
        (VOID**)&gop
    );

    if (EFI_ERROR(status)) {
        efi_printf(console, "uefi-fb: framebuffer not available\r\n");
        return;
    }

    LitbootFramebuffer fb = {
        .tag = {
            .type = LITBOOT_FRAMEBUFFER_TAG,
            .size = sizeof(LitbootFramebuffer),
            .next = 0
        }
    };

    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* mode = gop->Mode;

    efi_printf(console, "uefi-fb: framebuffer found:\r\n");
    efi_printf(console, "  base=0x%llx size=%llu\r\n", mode->FrameBufferBase, mode->FrameBufferSize);
    efi_printf(console, "  resolution=%llux%llu\r\n", mode->Info->HorizontalResolution, mode->Info->VerticalResolution);
    
    fb.base = mode->FrameBufferBase;
    
    switch (mode->Info->PixelFormat) {
        case PixelRedGreenBlueReserved8BitPerColor:
            fb.bpp = 32;
            fb.format = LITBOOT_FB_RGBX;
            break;
        case PixelBlueGreenRedReserved8BitPerColor:
            fb.bpp = 32;
            fb.format = LITBOOT_FB_BGRX;
            break;
        
        case PixelBitMask:
            fb.bpp = __builtin_popcount(
                mode->Info->PixelInformation.RedMask |
                mode->Info->PixelInformation.GreenMask |
                mode->Info->PixelInformation.BlueMask |
                mode->Info->PixelInformation.ReservedMask
            );
            fb.format = LITBOOT_FB_MASK;
            fb.red_mask = mode->Info->PixelInformation.RedMask;
            fb.green_mask = mode->Info->PixelInformation.GreenMask;
            fb.blue_mask = mode->Info->PixelInformation.BlueMask;
            fb.reserved_mask = mode->Info->PixelInformation.ReservedMask;
            break;
            
        case PixelFormatMax:
        case PixelBltOnly:
            efi_printf(console, "uefi-fb: not an MMIO framebuffer(blt-only)\r\n");
            return;
    }
    
    fb.pitch = mode->Info->PixelsPerScanLine * (fb.bpp / 8);
    
    efi_printf(console, "  bpp=%u format=%u\r\n", fb.bpp, mode->Info->PixelFormat);

    add_boot_tag(bs, console, &fb.tag);
}