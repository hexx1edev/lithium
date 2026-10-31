#pragma once

#include <pci.h>

typedef struct {
    uint32_t dword[16];
} NVMeSQE;

typedef struct {
    uint32_t result;
    uint32_t reserved;
    uint16_t sq_head;
    uint16_t sq_id;
    uint16_t command_id;
    uint16_t status;
} NVMeCQE;

typedef struct {
    uint32_t nsid;
    uint32_t block_size;
    uint64_t block_count;
} NVMeNamespace;

typedef struct {
    volatile uint8_t* mmio;

    NVMeSQE* admin_sq;
    volatile NVMeCQE* admin_cq;

    uint64_t admin_sq_dma;
    uint64_t admin_cq_dma;

    uint16_t queue_depth;
    uint16_t sq_tail;
    uint16_t cq_head;
    uint8_t cq_phase;

    uint32_t doorbell_stride;

    uint16_t next_cid;

    NVMeNamespace ns;
} NVMeController;

bool nvme_init(PciDevice* dev, NVMeController* nvme);