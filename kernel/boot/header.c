#include "header.h"
#include <litboot.h>
#include <stddef.h>

__attribute__((section(".litboot"))) LitbootHeader litboot_header = {
    .magic = "LITBOOT ",
    .version = LITBOOT_VERSION,
    .first_tag = NULL
};