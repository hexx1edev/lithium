#include "nvme.h"
#include <printf.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <timer.h>
#include <memory.h>
#include <math.h>

#define NVME_CAP   0x00
#define NVME_VS    0x08
#define NVME_CC    0x14
#define NVME_CSTS  0x1C
#define NVME_AQA   0x24
#define NVME_ASQ   0x28
#define NVME_ACQ   0x30

#define NVME_DOORBELL_BASE 0x1000

#define NVME_CC_EN   (1u << 0)
#define NVME_CSTS_RDY (1u << 0)
#define NVME_CSTS_CFS (1u << 1)

#define NVME_ADMIN_Q_DEPTH 64

static NVMeSQE admin_sq[64] __attribute__((aligned(4096)));
static volatile NVMeCQE admin_cq[64] __attribute__((aligned(4096)));

static inline uint32_t nvme_read32(NVMeController* nvme, uint32_t offset) {
    return *(volatile uint32_t*)(nvme->mmio + offset);
}

static inline void nvme_write32(NVMeController* nvme, uint32_t offset, uint32_t value) {
    *(volatile uint32_t*)(nvme->mmio + offset) = value;
}

static inline uint64_t nvme_read64(NVMeController* nvme, uint32_t offset) {
    uint64_t lo = nvme_read32(nvme, offset);
    uint64_t hi = nvme_read32(nvme, offset + 4);

    return lo | (hi << 32);
}

static inline void nvme_write64(NVMeController* nvme, uint32_t offset, uint64_t value) {
    nvme_write32(nvme, offset, (uint32_t)value);
    nvme_write32(nvme, offset + 4, (uint32_t)(value >> 32));
}

static inline void nvme_dma_barrier(void)
{
    asm volatile ("fence iorw, iorw" ::: "memory");
}

bool nvme_admin_submit(NVMeController* nvme, const NVMeSQE* command, NVMeCQE* completion, uint64_t timeout_ms) {
    uint16_t cid = nvme->next_cid++;

    NVMeSQE entry = *command;
    entry.dword[0] = (entry.dword[0] & 0xFFFFu) | ((uint32_t)cid << 16);

    nvme->admin_sq[nvme->sq_tail] = entry;

    nvme_dma_barrier();

    nvme->sq_tail = (nvme->sq_tail + 1) % nvme->queue_depth;

    // Doorbell is used to notify controller that tail has changed and new command should be executed
    nvme_write32(nvme, NVME_DOORBELL_BASE, nvme->sq_tail);

    volatile NVMeCQE* cqe = &nvme->admin_cq[nvme->cq_head];

    uint64_t start = timer_milliseconds();
    uint16_t status;

    while (true) {
        status = cqe->status;

        if ((status & 1u) == nvme->cq_phase)
            break;
    
        uint32_t csts = nvme_read32(nvme, NVME_CSTS);

        if (csts & NVME_CSTS_CFS)
            return false;

        if (timer_milliseconds() - start >= timeout_ms) {
            uint32_t cc = nvme_read32(nvme, NVME_CC);

            printf("[nvme] response timeout, CC=%x CSTS=%x\n", cc, csts);
            return false;
        }
    }

    nvme_dma_barrier();

    memcpy(completion, (void*) cqe, sizeof(NVMeCQE));
    completion->status = status;

    bool matches = completion->sq_id == 0 && completion->command_id == cid;
    uint16_t sc = (status >> 1) & 0xFFu;
    uint16_t sct = (status >> 9) & 0x7u;
    bool success = matches && sc == 0 && sct == 0;

    nvme->cq_head++;

    if (nvme->cq_head == nvme->queue_depth) {
        nvme->cq_head = 0;
        nvme->cq_phase ^= 1;
    }

    nvme_dma_barrier();

    nvme_write32(nvme, NVME_DOORBELL_BASE + nvme->doorbell_stride, nvme->cq_head);

    return success;
}

static bool nvme_identify_controller(NVMeController* nvme) {
    static uint8_t data[4096] __attribute__((aligned(4096)));
    memset(data, 0, sizeof(data));

    uint64_t dma = (uint64_t)data;

    NVMeSQE cmd = {0};
    cmd.dword[0] = 0x06; // Identify
    cmd.dword[6] = (uint32_t)dma; // PRP1 lower 32 bits
    cmd.dword[7] = (uint32_t)(dma >> 32); // PRP1 higher 32 bits
    cmd.dword[10] = 1; // CNS: Identify Controller

    NVMeCQE completion = {0};

    if (!nvme_admin_submit(nvme, &cmd, &completion, 5000)) {
        printf("[nvme] identify failed, status=%x\n", completion.status);
        return false;
    }

    char serial[21];
    char model[41];
    char firmware[9];

    memcpy(serial, data + 4, 20);
    memcpy(model, data + 24, 40);
    memcpy(firmware, data + 64, 8);

    serial[20] = '\0';
    model[40] = '\0';
    firmware[8] = '\0';

    printf("[nvme] model: %s\n", model);
    printf("[nvme] serial: %s\n", serial);
    printf("[nvme] firmware: %s\n", firmware);

    return true;
}

static bool nvme_identify_namespace(NVMeController* nvme) {
    static uint8_t data[4096] __attribute__((aligned(4096)));
    memset(data, 0, sizeof(data));

    uint64_t dma = (uint64_t)data;

    NVMeSQE cmd = {0};
    cmd.dword[0] = 0x06; // Identify
    cmd.dword[1] = 0; // Return active NSID more than zero
    cmd.dword[6] = (uint32_t)dma; // PRP1 lower 32 bits
    cmd.dword[7] = (uint32_t)(dma >> 32); // PRP1 higher 32 bits
    cmd.dword[10] = 2; // CNS: Identify Namespaces

    NVMeCQE completion = {0};

    if (!nvme_admin_submit(nvme, &cmd, &completion, 5000)) {
        printf("[nvme] namespace list failed, status=%x\n", completion.status);
        return false;
    }

    // Do identify for first NSID
    uint32_t nsid;
    memcpy(&nsid, data, sizeof(nsid));

    if (nsid == 0) {
        printf("[nvme] no active namespaces\n");
        return false;
    }
    
    memset(data, 0, sizeof(data));
    memset(&completion, 0, sizeof(completion));

    cmd.dword[1] = nsid;
    cmd.dword[10] = 0; // CNS: Identify Namespace

    if (!nvme_admin_submit(nvme, &cmd, &completion, 5000)) {
        printf("[nvme] identify namespace failed, status=%x\n", completion.status);
        return false;
    }

    uint64_t block_count;
    memcpy(&block_count, data, sizeof(block_count));

    uint8_t nlbaf = data[25];
    uint8_t flbas = data[26];

    if (nlbaf > 15) {
        printf("[nvme] extended LBA formats unsupported yet \n");
        return false;
    }

    uint8_t format = flbas & 0x0F;

    if (format > nlbaf || block_count == 0) {
        printf("[nvme] invalid namespace format or size\n");
        return false;
    }

    const uint8_t* lbaf = data + 128 + 4 * format;

    uint16_t metadata_size = (uint16_t)lbaf[0] | ((uint16_t)lbaf[1] << 8);
    uint8_t lbads = lbaf[2];
    uint8_t protection_type = data[29] & 7;

    // Only 512/4096  blocks are supported
    if (metadata_size != 0 || protection_type != 0 || (lbads != 9 && lbads != 12)) {
        printf("[nvme] unsupported LBA format\n");
        return false;
    }

    nvme->ns.nsid = nsid;
    nvme->ns.block_count = block_count;
    nvme->ns.block_size = 1 << lbads;

    printf("[nvme] namespace=%u blocks=%llu block_size=%u\n", nvme->ns.nsid, nvme->ns.block_count, nvme->ns.block_size);

    return true;
}

bool nvme_init(PciDevice* dev, NVMeController* nvme) {
    nvme->mmio = (volatile uint8_t*) dev->bar0;

    // Read capabilities
    uint64_t cap = nvme_read64(nvme, NVME_CAP);
    uint32_t version = nvme_read32(nvme, NVME_VS);

    uint32_t mqes = (uint32_t)(cap & 0xFFFF) + 1;
    uint32_t mpsmin = (cap >> 48) & 0xF;
    uint32_t mpsmax = (cap >> 52) & 0xF;
    uint32_t css = (cap >> 37) & 0xFF;

    nvme->doorbell_stride = 4u << ((cap >> 32) & 0xF);

    printf("[nvme] version: %x\n", version);
    printf("[nvme] max queue entries: %u\n", mqes);

    if (mpsmin != 0 || mpsmax < mpsmin ||
        !(css & 1)) {
        printf("[nvme] unsupported capabilities\n");
        return false;
    }

    // Disable controller
    uint32_t cc = nvme_read32(nvme, NVME_CC);
    if (cc & NVME_CC_EN)
        nvme_write32(nvme, NVME_CC, cc & ~NVME_CC_EN);

    uint8_t timeout_units = (cap >> 24) & 0xFF;
    uint64_t timeout_ms = (uint64_t)timeout_units * 500;

    uint64_t start = timer_milliseconds();

    while (true) {
        uint32_t csts = nvme_read32(nvme, NVME_CSTS);

        if ((csts & NVME_CSTS_RDY) == 0) {
            break;
        }

        uint64_t current = timer_milliseconds();
        if (current - start > timeout_ms) {
            uint32_t cc = nvme_read32(nvme, NVME_CC);

            printf("[nvme] response timeout, CC=%x CSTS=%x\n", cc, csts);
            return false;
        }
    }

    memset(admin_sq, 0, 64 * sizeof(NVMeSQE));
    memset((void*) admin_cq, 0, 64 * sizeof(NVMeCQE));

    nvme->queue_depth = MIN(64, mqes);
    nvme->sq_tail = 0;
    nvme->cq_head = 0;
    nvme->cq_phase = 1;
    nvme->admin_sq = admin_sq;
    nvme->admin_cq = admin_cq;
    nvme->admin_sq_dma = (uint64_t)admin_sq;
    nvme->admin_cq_dma = (uint64_t)admin_cq;

    // Write SQ and CQ addresses
    uint32_t qsize = nvme->queue_depth - 1;
    nvme_write32(nvme, NVME_AQA, qsize | (qsize << 16));
    nvme_write64(nvme, NVME_ASQ, nvme->admin_sq_dma);
    nvme_write64(nvme, NVME_ACQ, nvme->admin_cq_dma);

    nvme_dma_barrier();

    // Enable device
    uint32_t config = NVME_CC_EN | (6u << 16) | (4u << 20);
    nvme_write32(nvme, NVME_CC, config);

    start = timer_milliseconds();

    while (true) {
        uint32_t csts = nvme_read32(nvme, NVME_CSTS);
        
        if (csts & NVME_CSTS_CFS) {
            printf("[nvme] controller fatal error, CSTS=%x\n", csts);
            return false;
        }

        if (csts & NVME_CSTS_RDY)
            break;

        uint64_t current = timer_milliseconds();
        if (current - start > timeout_ms) {
            uint32_t cc = nvme_read32(nvme, NVME_CC);

            printf("[nvme] response timeout, CC=%x CSTS=%x\n", cc, csts);
            return false;
        }
    }

    printf("[nvme] controller ready\n");

    nvme->next_cid = 0;

    printf("[nvme] identifying controller\n");
    if (!nvme_identify_controller(nvme)) return false;
    printf("[nvme] identifying namespace\n");
    if (!nvme_identify_namespace(nvme)) return false;

    return true;
}