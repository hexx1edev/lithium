#!/bin/sh
set -e

cd -- "$(dirname -- "$0")"

qemu-system-riscv64 -M virt -m 512M -nographic -bios default \
    -kernel build/litboot.elf \
    -drive file=disk.img,format=raw,if=none,id=nvme0 \
    -device nvme,drive=nvme0,serial=litboot-disk
