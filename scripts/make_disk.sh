#!/usr/bin/env bash
set -euo pipefail

DISK_IMG="build/disk.img"
ESP_IMG="build/esp.img"
MAIN_IMG="build/main.img"

rm -f "$ESP_IMG" "$MAIN_IMG" "$DISK_IMG"

# 8 MB ESP (FAT)
truncate -s 8M "$ESP_IMG"
mkfs.fat -n ESP "$ESP_IMG" >/dev/null
mmd -i "$ESP_IMG" ::/EFI ::/EFI/BOOT
mcopy -i "$ESP_IMG" build/litboot/BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI

# 248 MB main partition (FAT32)
truncate -s 248M "$MAIN_IMG"
mkfs.fat -F 32 -n LITHIUM "$MAIN_IMG" >/dev/null
mmd -i "$MAIN_IMG" ::/boot
mcopy -i "$MAIN_IMG" litboot.conf ::/boot/litboot.conf
mcopy -i "$MAIN_IMG" build/kernel/lithium.elf ::/boot/lithium.elf

# 257 MB disk image (256 MB partitions + GPT overhead)
gptool create "$DISK_IMG" 257M
gptool mkpart "$DISK_IMG" 8M efi ESP
gptool mkpart "$DISK_IMG" 248M microsoft LITHIUM

gptool write "$DISK_IMG" 1 "$ESP_IMG"
gptool write "$DISK_IMG" 2 "$MAIN_IMG"

rm -f "$ESP_IMG" "$MAIN_IMG"
