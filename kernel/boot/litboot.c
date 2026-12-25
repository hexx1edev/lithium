#include <boot.h>

__attribute__((section(".litboot"))) LitbootHeader litboot_header = {
    .magic = "LITBOOT ",
    .version = LITBOOT_VERSION,
};