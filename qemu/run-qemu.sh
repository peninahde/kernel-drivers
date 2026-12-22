#!/bin/bash
# Boot my kernel in a QEMU ARM64 guest.
# Usage: ./run-qemu.sh            (interactive; press Ctrl-A then X to quit QEMU)
# Extra arguments are passed to QEMU, e.g. ./run-qemu.sh -device edu
set -euo pipefail

KERNEL="${KERNEL:-$HOME/linux/arch/arm64/boot/Image}"
INITRD="${INITRD:-$HOME/qemu-guest/initramfs.cpio.gz}"
SHARE="${SHARE:-$HOME/qemu-guest/share}"   # appears as /mnt/share in the guest

exec qemu-system-aarch64 \
    -machine virt \
    -cpu max \
    -smp 4 \
    -m 2G \
    -kernel "$KERNEL" \
    -initrd "$INITRD" \
    -append "console=ttyAMA0 panic=-1" \
    -nographic \
    -virtfs "local,path=$SHARE,mount_tag=share,security_model=none,id=share" \
    "$@"
