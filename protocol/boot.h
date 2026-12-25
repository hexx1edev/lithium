#pragma once

#include <stdint.h>

#define LITBOOT_VERSION 1
#define LITBOOT_LOAD_ADDR 0xFFFFFFFF80000000

typedef struct {
    char magic[8];          // 'LITBOOT '
    uint8_t version;        // Currently 1
} LitbootHeader;
