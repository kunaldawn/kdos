## About

libblockdev is a library for working with block devices, which are disks, partitions and anything
else the kernel presents as a disk. It is the library [udisks2](#port-udisks2) does its
block-device work through. It has a plugin per technology (partitions, filesystems, LVM, MD RAID,
encryption, NVMe, SMART), and loads them by the soname lists in
`/etc/libblockdev/3/conf.d/00-default.cfg`. A soname is the versioned name a shared library
is loaded by. The `smart` plugin is `libbd_smart.so.3`, built on [libatasmart](#port-libatasmart),
with `libbd_smartmontools.so.3` as its fallback.

## Patches

`c-locale-strerror.patch` changes how one macro is defined, and stops a crash on
[musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses. The fs,
NVMe, SMART and device-utility code pass `_C_LOCALE` to `strerror_l()`, the C function that turns
an error number into a message in a given locale. The patch defines `_C_LOCALE` as
`newlocale (LC_ALL_MASK, "C", (locale_t) 0)`. Upstream defines it as `(locale_t) 0`.

glibc's `strerror_l()` takes a null locale as the current one, but musl's reads the locale's
`LC_MESSAGES` slot, so every error path that formats `errno` faults at address `0x28` inside
`libc.so`. udisksd hits one on every SATA disk whose SMART data cannot be read, QEMU's emulated
AHCI disk among them, and dies on the worker thread that refreshes SMART. The bus starts it again
on the next call and it crashes again, so Solid, Dolphin's Places panel and the Device Notifier
lose every device.

`newlocale()` of `"C"` with no base returns the C library's static C locale on both C libraries,
so the macro allocates nothing and cannot fail. The patch is to be offered upstream.
