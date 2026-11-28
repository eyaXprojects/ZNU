# ZNU kernel build. Freestanding x86_64 ELF, higher-half, no libc.
.SUFFIXES:

OUT              ?= ../build/kernel
LIMINE_DIR       ?= ../third_party/limine
ZNU_TEST         ?= 0
# Use TOOLCHAIN_PREFIX=x86_64-elf- for a cross toolchain (recommended).
TOOLCHAIN_PREFIX ?=
CC := $(TOOLCHAIN_PREFIX)gcc
LD := $(TOOLCHAIN_PREFIX)ld

VERSION := 0.1.0-m1

SRCS := \
    arch/x86_64/boot/entry.S \
    arch/x86_64/serial.c \
    boot/bootinfo_limine.c \
    drivers/video/fbcon.c \
    drivers/video/font8x8.c \
    kernel/klog.c \
    kernel/main.c \
    kernel/panic.c \
    lib/string.c

OBJS := $(addprefix $(OUT)/,$(addsuffix .o,$(SRCS)))

CPPFLAGS := -I include -isystem $(LIMINE_DIR) \
    -DZNU_VERSION='"$(VERSION)"' -MMD -MP
ifeq ($(ZNU_TEST),1)
CPPFLAGS += -DZNU_TEST=1
endif

# No SSE/x87: the kernel never touches FPU state, so interrupt paths need not save it.
# No red zone: interrupts would corrupt it. mcmodel=kernel: linked in the top 2 GiB.
CFLAGS := -std=gnu11 -g -O2 -Wall -Wextra -Wstrict-prototypes -Wmissing-prototypes \
    -ffreestanding -fno-stack-protector -fno-stack-check -fno-pic -fno-pie -fno-lto \
    -fcf-protection=none -fno-omit-frame-pointer -ffunction-sections -fdata-sections \
    -m64 -march=x86-64 -mabi=sysv -mno-80387 -mno-mmx -mno-sse -mno-sse2 \
    -mno-red-zone -mcmodel=kernel

LDFLAGS := -m elf_x86_64 -nostdlib -static -z max-page-size=0x1000 \
    --gc-sections -T linker.ld

.PHONY: all
all: $(OUT)/znu.elf

$(OUT)/znu.elf: linker.ld $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) -o $@

# Stop GCC from turning the bodies of memcpy/memset into calls to themselves.
$(OUT)/lib/string.c.o: CFLAGS += -fno-tree-loop-distribute-patterns

$(OUT)/%.c.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OUT)/%.S.o: %.S
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

-include $(OBJS:.o=.d)
