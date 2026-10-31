export ARCH_CFLAGS := \
    --target=riscv64-unknown-elf \
    -march=rv64gc \
    -mabi=lp64 \
	-mcmodel=medany \
	-mno-relax

export ARCH_LDFLAGS := \
    --target=riscv64-unknown-elf \
    -fuse-ld=lld \
    -march=rv64gc \
    -mabi=lp64 \
	-mcmodel=medany \
	-mno-relax \
	-Wl,--no-relax

export CC := clang
export LD := clang
export AR := llvm-ar
export OBJCOPY := llvm-objcopy
