# kernel-drivers

Linux kernel drivers, written from scratch and developed in a QEMU ARM64 guest:

- `/dev/ringbuf`: a character device backed by a circular buffer (in progress)
- a PCI driver for QEMU's `edu` device, with interrupts and DMA (planned)

Everything is built against my own Linux kernel with lockdep and KASAN
turned on, so locking and memory bugs get reported instead of hiding.
Ringbuf is later validated once on a Raspberry Pi 5.

## Status

| Component                               | Status      | Date      |
| --------------------------------------- | ----------- | --------- |
| Dev environment (Ubuntu ARM64 VM, QEMU) | done        | 21 Dec    |
| Kernel 7.3.10 with lockdep + KASAN      | built       | 21 Dec    |
| Boot in QEMU (initramfs, 9p shared folder) | done     | 22 Dec    |
| hello module (load, unload, parameter)  | done        | 22 Dec    |
| /dev/ringbuf read/write + mutex         | done        | 23 Dec    |
| /dev/ringbuf blocking, poll, stress test | planned    | 24-26 Dec |
| edu PCI driver (IRQ, DMA)               | planned     | 27-29 Dec |

## Progress log

**21 Dec.** Built Linux 7.3.10 for ARM64 with lockdep (warns about
possible deadlocks) and KASAN (catches out-of-bounds and use-after-free).
Drivers run inside the kernel, so a bug there can crash the whole machine.
That is why I develop in QEMU, where a crash only restarts the emulator.

**22 Dec.** Built a tiny root filesystem (BusyBox initramfs) and booted
my kernel in QEMU. Wrote my first kernel module, which takes a `name`
parameter. Loading and unloading it gave no lockdep or KASAN reports.

**23 Dec.** Wrote `/dev/ringbuf`, a misc device backed by a 4096-byte
circular buffer with `read` and `write`. A mutex protects the buffer, not
a spinlock, because `copy_to_user` and `copy_from_user` can sleep. Each
copy is split in two when it wraps past the end of the array. `echo` and
`cat` round-trip data. A 3000-byte write that wraps came back identical
(checked with `cmp`), with no lockdep or KASAN reports. Reads on an empty
buffer return 0 and writes to a full buffer return `-ENOSPC` for now;
blocking and `poll` come next.

## Setup

- Host: MacBook Air (Apple Silicon), Ubuntu ARM64 VM in OrbStack
- Kernel: Linux v7.3.10, `make defconfig` plus `qemu/debug.config`
- Emulator: qemu-system-aarch64 10.2

## Layout

    qemu/debug.config   kernel options added on top of defconfig
    ringbuf/            /dev/ringbuf module (ringbuf.c) and its Makefile
