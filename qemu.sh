#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"

if [[ ! -f build/esp/EFI/BOOT/BOOTX64.EFI ]]; then
    echo "Run make and ./make_disk.sh first." >&2
    exit 1
fi

if [[ ! -f build/OVMF_VARS.fd ]]; then
    cp "$OVMF_VARS" build/OVMF_VARS.fd
fi

exec qemu-system-x86_64 \
    -machine q35 \
    -m 256M \
    -drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE" \
    -drive if=pflash,format=raw,file=build/OVMF_VARS.fd \
    -drive format=raw,file=fat:rw:build/esp \
    -net none \
    "$@"
