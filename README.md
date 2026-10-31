# Lithium

Lithium is a small and lightweight 64-bit monolithic multi-architecture kernel(and bootloader), written in C.

## How it works

All kernel sources are placed in `kernel` directory. libk and libfdt are placed in dedicated directories.

Lithium splits into 3 parts:
- Architecture-specific code
- Drivers code
- Generic kernel code

### Arch code

Architecture-specific code is placed in `arch/<architecture>` directory, it contains linker script,  
entry point and HAL implementation, that allows kernel do miscellaneous things without worrying,  
what platform it's running on.

### Drivers code

Drivers code is placed in `drivers` directory, it contains code, that allows kernel to  
interact(initialize, deinitialize, use) different devices without worrying about how they work.

To init drivers kernel calls probe, that walks over FDT and matches known device drivers.

### Generic kernel code

Generic kernel code is placed in `kernel` directory, it contains actual kernel code,  
that orchestrates drivers, manages memory, processes and power(in future), provides API for apps,  
handles exceptions and does generally all work.

### libfdt

libfdt is a small standalone library, that kernel uses to work with FDT.

### libk

libk implements essential functions from libc, that kernel uses.

### litboot

litboot is a minimal RISC-V bootloader that runs under OpenSBI on QEMU's `virt` machine. It currently prints `Hello, World!` through the UART using libk's printf callback, then waits. Kernel and ramdisk loading are not implemented yet.

## Building

Before build, you can set target architecture in `config.mk` by setting ARCH variable to one of the following values:

- riscv

Install Clang, LLD, LLVM tools (`llvm-ar` and `llvm-objcopy`), `make`, and `cpio`, then run `make all` to build the project. Clang must support the RISC-V target; no separate cross compiler is needed.

## Testing

Run `make all`, then `./make_disk.sh` and `./qemu_riscv.sh` to boot `build/litboot.elf` with QEMU's default OpenSBI firmware. The build also produces `build/litboot.bin`. After the OpenSBI banner, litboot prints `Hello, World!`. Press Ctrl-A followed by X to exit QEMU.

`make_disk.sh` requires `sgdisk` (gdisk), `mkfs.fat` (dosfstools), and `mcopy` (mtools). It recreates `disk.img` as a 128 MiB GPT disk with one FAT32 partition containing the repository's `message.txt`, without root privileges or mounting. QEMU attaches it as a PCI NVMe device; litboot does not read it yet.
