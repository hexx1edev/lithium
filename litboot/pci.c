#include "pci.h"
#include <printf.h>
#include <libfdt.h>
#include <stdbool.h>
#include <stdint.h>

static uint64_t pci_addr;
static uint64_t mmio_pci_base;
static uint64_t mmio_cpu_base;
static uint64_t mmio_size;

static uint64_t read_cells(const fdt32_t* cells, int count) {
    uint64_t value = 0;
    for (int i = 0; i < count; i++)
        value = (value << 32) | fdt32_to_cpu(cells[i]);
    return value;
}

bool pci_init(const void* fdt) {
    pci_addr = 0;
    mmio_size = 0;
    printf("[pci] searching for PCI bus in FDT\n");

    int node = fdt_node_offset_by_compatible(fdt, -1, "pci-host-ecam-generic");

    if (node < 0) {
        printf("[pci] PCI bus is not found in FDT\n");
        return false;
    }

    int len;
    const fdt32_t* reg = fdt_getprop(fdt, node, "reg", &len);

    if (!reg || len < 16) {
        printf("[pci] invalid FDT entry\n");
        return false;
    }

    uint64_t ecam_base = ((uint64_t)fdt32_to_cpu(reg[0]) << 32) | fdt32_to_cpu(reg[1]);

    int parent = fdt_parent_offset(fdt, node);
    int parent_cells = parent < 0 ? -1 : fdt_address_cells(fdt, parent);
    if (fdt_address_cells(fdt, node) != 3 ||
        fdt_size_cells(fdt, node) != 2 ||
        (parent_cells != 1 && parent_cells != 2)) {
        printf("[pci] unsupported PCI ranges format\n");
        return false;
    }

    const fdt32_t* ranges = fdt_getprop(fdt, node, "ranges", &len);
    int entry_cells = 3 + parent_cells + 2;
    int entry_bytes = entry_cells * (int)sizeof(fdt32_t);
    if (!ranges || len <= 0 || len % entry_bytes != 0) {
        printf("[pci] invalid PCI ranges\n");
        return false;
    }

    for (int i = 0; i < len / (int)sizeof(fdt32_t); i += entry_cells) {
        const fdt32_t* range = ranges + i;
        uint32_t flags = fdt32_to_cpu(range[0]);

        // Non-prefetchable 32-bit window
        if ((flags & 0x43000000u) != 0x02000000u)
            continue;

        uint64_t pci_base = read_cells(range + 1, 2);
        uint64_t cpu_base = read_cells(range + 3, parent_cells);
        uint64_t size = read_cells(range + 3 + parent_cells, 2);
        if (!size || pci_base > UINT32_MAX ||
            size > (1ULL << 32) - pci_base || cpu_base > UINT64_MAX - size)
            continue;

        mmio_pci_base = pci_base;
        mmio_cpu_base = cpu_base;
        mmio_size = size;
        break;
    }
    if (!mmio_size) {
        printf("[pci] no usable PCI MMIO range\n");
        return false;
    }
    
    pci_addr = ecam_base;

    printf("[pci] found PCI ECAM at 0x%llx\n", ecam_base);
    printf("[pci] MMIO PCI=0x%llx CPU=0x%llx size=0x%llx\n",
           mmio_pci_base, mmio_cpu_base, mmio_size);

    return true;
}

void pci_enumerate() {
    printf("[pci] enumerating devices\n");

    for (uint32_t bus = 0; bus < 256; bus++) {
        for (uint32_t dev = 0; dev < 32; dev++) {
            for (uint32_t func = 0; func < 8; func++) {
                uint64_t addr = pci_addr + (bus << 20) + (dev << 15) + (func << 12);

                volatile uint32_t* config = (volatile uint32_t*) addr;

                uint32_t id = config[0];
                uint16_t vendor = id & 0xFFFF;
                uint16_t device = id >> 16;

                uint32_t class_reg = config[2];

                uint8_t prog_if  = (class_reg >> 8) & 0xFF;
                uint8_t subclass = (class_reg >> 16) & 0xFF;
                uint8_t class_id = (class_reg >> 24) & 0xFF;

                if (vendor == 0xFFFF)
                    continue;

                printf(
                    "[pci] %02x:%02x.%x vendor=%04x device=%04x class=%02x subclass=%02x prog_if=%02x\n",
                    bus, dev, func, vendor, device, class_id, subclass, prog_if
                );
            }
        }
    }
}

bool pci_find(uint8_t class, uint8_t subclass, uint8_t prog_if, PciDevice* out) {
    if (!out || !pci_addr || !mmio_size)
        return false;
    for (uint32_t bus = 0; bus < 256; bus++) {
        for (uint32_t dev = 0; dev < 32; dev++) {
            for (uint32_t func = 0; func < 8; func++) {
                uint64_t addr = pci_addr + (bus << 20) + (dev << 15) + (func << 12);

                volatile uint32_t* config = (volatile uint32_t*) addr;

                uint32_t id = config[0];
                uint16_t vendor = id & 0xFFFF;
                uint16_t device = id >> 16;

                uint32_t class_reg = config[2];

                uint8_t _prog_if  = (class_reg >> 8) & 0xFF;
                uint8_t _subclass = (class_reg >> 16) & 0xFF;
                uint8_t class_id = (class_reg >> 24) & 0xFF;

                if (vendor == 0xFFFF)
                    continue;

                if (class == class_id && subclass == _subclass && prog_if == _prog_if) {
                    uint32_t bar0 = config[4];

                    if (bar0 & 1) continue; // I/O, not MMIO

                    printf(
                        "[pci] found device: %02x:%02x.%x vendor=%04x device=%04x class=%02x subclass=%02x prog_if=%02x\n",
                        bus, dev, func, vendor, device, class_id, subclass, prog_if
                    );

                    out->bus = bus;
                    out->device = dev;
                    out->function = func;

                    out->vendor_id = vendor;
                    out->device_id = device;

                    out->class_code = class_id;
                    out->subclass = _subclass;
                    out->prog_if = _prog_if;

                    bool is_64bit = ((bar0 >> 1) & 3) == 2;

                    uint64_t addr = bar0 & ~0xFULL;

                    if (is_64bit) {
                        uint32_t bar1 = config[5];
                        addr |= (uint64_t) bar1 << 32;
                    }

                    if (((bar0 >> 1) & 3) != 0 && !is_64bit)
                        return false;

                    // 16-bit command access to avoid corrupring status W1C bits
                    volatile uint16_t* command = (volatile uint16_t*)((uint64_t)config + 4);
                    uint16_t saved_command = *command;
                    
                    if (addr == 0) {
                        printf("[pci] device BAR0 is unassigned, assigning\n");
                        *command = saved_command & ~0x2u;

                        // Write all 1's - device will clear them and write min size
                        uint32_t saved_hi = is_64bit ? config[5] : 0;
                        config[4] = UINT32_MAX;
                        if (is_64bit)
                            config[5] = UINT32_MAX;
                        
                        asm volatile ("fence iorw, iorw" ::: "memory");
                        
                        // Read mask
                        uint64_t mask = config[4] & ~0xFULL;
                        if (is_64bit)
                            mask |= (uint64_t)config[5] << 32;
                        else
                            mask |= 0xFFFFFFFF00000000ULL;
                        
                        config[4] = bar0;
                        if (is_64bit)
                            config[5] = saved_hi;

                        uint64_t size = ~mask + 1;
                        if (!size || (size & (size - 1)) ||
                            mmio_pci_base > UINT64_MAX - (size - 1)) {
                            *command = saved_command;
                            printf("[pci] device returned invalid response\n");
                            return false;
                        }
                        
                        // Simple mapping at the start of MMIO window
                        addr = (mmio_pci_base + size - 1) & ~(size - 1);
                        if (addr - mmio_pci_base >= mmio_size || size > mmio_size - (addr - mmio_pci_base)) {
                            *command = saved_command;
                            printf("[pci] BAR0 does not fit MMIO range\n");
                            return false;
                        }

                        // Save BAR0
                        config[4] = (uint32_t)addr | (bar0 & 0xFu);
                        if (is_64bit)
                            config[5] = (uint32_t)(addr >> 32);
                    }
                    
                    if (addr < mmio_pci_base || addr - mmio_pci_base >= mmio_size) {
                        *command = saved_command;
                        printf("[pci] BAR0 outside MMIO range\n");
                        return false;
                    }
                    
                    *command = saved_command | 0x6u;
                    asm volatile ("fence iorw, iorw" ::: "memory");

                    // Convert PCI to CPU address
                    addr = mmio_cpu_base + (addr - mmio_pci_base);

                    printf("[pci] device BAR0: %llx\n", addr);

                    out->bar0 = addr;

                    return true;
                }
            }
        }
    }

    return false;
}
