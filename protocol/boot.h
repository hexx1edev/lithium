#pragma once

#include <stdint.h>

typedef struct {
    char magic[8];          // 'LITBOOT '
    uint8_t version;        // Currently 1
} LitbootHeader;
