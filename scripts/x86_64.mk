export ARCH_CFLAGS := \
    --target=x86_64-unknown-elf \
    -march=x86-64 \
    -mcmodel=kernel \
    -mno-red-zone \
    -mgeneral-regs-only \
    -fno-pic \
    -fno-pie \
    -fno-stack-protector

export ARCH_LDFLAGS := \
    --target=x86_64-unknown-elf \
    -fuse-ld=lld \
    -march=x86-64 \
    -mcmodel=kernel \
    -Wl,-no-pie

export CC := clang
export LD := clang
export AR := llvm-ar
export OBJCOPY := llvm-objcopy
