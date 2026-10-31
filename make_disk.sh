#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

mkdir -p build/esp/EFI/BOOT
cp build/litboot/BOOTX64.EFI build/esp/EFI/BOOT/BOOTX64.EFI
cp message.txt build/esp/message.txt