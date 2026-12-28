#pragma once

#include <stdint.h>

#define LITBOOT_VERSION 1
#define LITBOOT_LOAD_ADDR 0xFFFFFFFF80000000

typedef struct {
    uint8_t type;
    uint16_t size;
    void* next;
} LitbootTag;

#define LITBOOT_FRAMEBUFFER_TAG 0
#define LITBOOT_FB_BGRX 0
#define LITBOOT_FB_RGBX 1
#define LITBOOT_FB_MASK 2
typedef struct {
    LitbootTag tag;
    
    uintptr_t base;
    
    uint32_t width;
    uint32_t height;
    uint32_t pitch;

    uint32_t bpp;
    uint8_t format;

    uint32_t red_mask;
    uint32_t green_mask;
    uint32_t blue_mask;
    uint32_t reserved_mask;
} LitbootFramebuffer;

typedef struct {
    char magic[8];          // 'LITBOOT '
    uint8_t version;        // Currently 1

    void* first_tag;
} LitbootHeader;
