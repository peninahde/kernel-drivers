#!/bin/bash
# Build a tiny root filesystem (initramfs) for the QEMU guest.
# Output: ~/qemu-guest/initramfs.cpio.gz  (outside the repo, never committed)
set -euo pipefail

OUT="$HOME/qemu-guest"
ROOT="$OUT/rootfs"

# 1. Start from an empty folder tree
rm -rf "$ROOT"
mkdir -p "$ROOT"/{bin,sbin,proc,sys,dev,mnt/share,root,tmp}

# 2. Copy BusyBox (static: needs no other files) and make one link per command
cp /usr/bin/busybox "$ROOT/bin/busybox"
for applet in $(/usr/bin/busybox --list); do
    [ "$applet" = busybox ] || ln -sf busybox "$ROOT/bin/$applet"
done

# 3. Write /init, the first program the kernel runs (PID 1)
cat > "$ROOT/init" <<'EOF'
#!/bin/busybox sh
export PATH=/bin:/sbin

mount -t proc     none /proc
mount -t sysfs    none /sys
mount -t devtmpfs none /dev

# Shared folder from the Ubuntu VM. "share" must match mount_tag in the QEMU command.
mount -t 9p -o trans=virtio,version=9p2000.L share /mnt/share \
    || echo "init: shared folder NOT mounted"

echo "init: booted kernel $(uname -r)"
exec setsid cttyhack sh
EOF
chmod +x "$ROOT/init"

# 4. Pack everything into one compressed archive the kernel can unpack into RAM
( cd "$ROOT" && find . | cpio -o -H newc --owner root:root 2>/dev/null | gzip -9 ) \
    > "$OUT/initramfs.cpio.gz"

ls -lh "$OUT/initramfs.cpio.gz"
