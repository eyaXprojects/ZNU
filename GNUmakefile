# ZNU top-level build. Produces a hybrid BIOS/UEFI bootable ISO.
.SUFFIXES:

BUILD_DIR     ?= build
ZNU_TEST      ?= 0
LIMINE_DIR    := third_party/limine
LIMINE_URL    := https://github.com/limine-bootloader/limine.git
LIMINE_BRANCH := v8.x-binary
# Set to a commit hash to pin the bootloader exactly (recommended for releases).
LIMINE_COMMIT ?=
QEMU          ?= qemu-system-x86_64
OVMF          ?= /usr/share/ovmf/OVMF.fd

KERNEL_ELF := $(BUILD_DIR)/kernel/znu.elf
ISO_ROOT   := $(BUILD_DIR)/iso_root
ISO        := $(BUILD_DIR)/znu.iso

export SOURCE_DATE_EPOCH ?= 0

.PHONY: all kernel iso run run-uefi test clean distclean
all: iso

$(LIMINE_DIR)/limine.h:
	rm -rf $(LIMINE_DIR)
	git clone --depth=1 --branch=$(LIMINE_BRANCH) $(LIMINE_URL) $(LIMINE_DIR)
ifneq ($(LIMINE_COMMIT),)
	git -C $(LIMINE_DIR) fetch --depth=1 origin $(LIMINE_COMMIT)
	git -C $(LIMINE_DIR) checkout --detach FETCH_HEAD
endif

$(LIMINE_DIR)/limine: $(LIMINE_DIR)/limine.h
	$(MAKE) -C $(LIMINE_DIR)

kernel: $(LIMINE_DIR)/limine.h
	$(MAKE) -C kernel OUT=$(abspath $(BUILD_DIR))/kernel \
	    LIMINE_DIR=$(abspath $(LIMINE_DIR)) ZNU_TEST=$(ZNU_TEST)

iso: kernel $(LIMINE_DIR)/limine
	rm -rf $(ISO_ROOT)
	mkdir -p $(ISO_ROOT)/boot/limine $(ISO_ROOT)/EFI/BOOT
	cp $(KERNEL_ELF) $(ISO_ROOT)/boot/znu.elf
	cp limine.conf $(LIMINE_DIR)/limine-bios.sys $(LIMINE_DIR)/limine-bios-cd.bin \
	    $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/BOOTX64.EFI $(LIMINE_DIR)/BOOTIA32.EFI $(ISO_ROOT)/EFI/BOOT/
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin \
	    -no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus \
	    -apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin \
	    -efi-boot-part --efi-boot-image --protective-msdos-label \
	    $(ISO_ROOT) -o $(ISO)
	$(LIMINE_DIR)/limine bios-install $(ISO)
	@echo "ISO ready: $(ISO)"

run: iso
	$(QEMU) -M q35 -m 512M -cdrom $(ISO) -boot d -serial stdio -no-reboot

run-uefi: iso
	$(QEMU) -M q35 -m 512M -bios $(OVMF) -cdrom $(ISO) -boot d -serial stdio -no-reboot

# Automated boot test: separate build tree with the QEMU exit hook compiled in.
test:
	$(MAKE) iso ZNU_TEST=1 BUILD_DIR=build-test
	sh scripts/test-boot.sh build-test/znu.iso build-test/serial.log

clean:
	rm -rf build build-test

distclean: clean
	rm -rf $(LIMINE_DIR)
