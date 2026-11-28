#!/bin/sh
# Boots the test ISO headless in QEMU and checks that the kernel reached the
# end of kmain. PASS requires both the serial marker and the debug-exit code.
set -u
ISO="${1:?usage: test-boot.sh <iso> <serial-log>}"
LOG="${2:?usage: test-boot.sh <iso> <serial-log>}"
QEMU="${QEMU:-qemu-system-x86_64}"
rm -f "$LOG"

timeout 60 "$QEMU" -M q35 -m 256M -cdrom "$ISO" -boot d \
    -display none -serial "file:$LOG" -no-reboot \
    -device isa-debug-exit,iobase=0xf4,iosize=0x04
rc=$?

echo "---- serial log ----"
cat "$LOG" 2>/dev/null
echo "--------------------"

# The kernel writes 0x10 to port 0xf4; QEMU exits with (0x10 << 1) | 1 = 33.
if [ "$rc" -ne 33 ]; then
    echo "FAIL: QEMU exit status $rc (expected 33; 124 = timeout, 0 = reset/triple fault)"
    exit 1
fi
if ! grep -q "ZNU: M1 boot OK" "$LOG"; then
    echo "FAIL: boot marker missing from serial log"
    exit 1
fi
echo "PASS: Milestone 1 boot test"

4. Kernel source
