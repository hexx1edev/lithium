#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <Uefi.h>

typedef struct {
    char* kernel_path;
    uint8_t kernel_path_len;
} config_t;

bool config_parse(config_t* out, char* config, EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* console);