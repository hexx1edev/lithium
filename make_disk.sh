#!/bin/sh
set -eu

PROJECT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
DISK="$PROJECT_DIR/disk.img"
MESSAGE="$PROJECT_DIR/message.txt"

truncate -s 0 "$DISK"
truncate -s 128M "$DISK"
sgdisk --clear --new=1:2048:260095 --typecode=1:0700 \
    --change-name=1:LITHIUM "$DISK"

mkfs.fat -F 32 -S 512 -h 2048 -n LITHIUM --offset=2048 "$DISK" 129024
mcopy -i "$DISK@@1048576" "$MESSAGE" ::/message.txt

echo "Created $DISK with message.txt on its FAT32 partition."
