## About
libblockdev is the library through which [udisks2](#port-udisks2) works on disks, with a plugin each for
partitions, filesystems, LVM, RAID, encryption, NVMe and SMART.

## Notes
`c-locale-strerror.patch` must stay until upstream has it. Upstream passes a null locale to
`strerror_l()`, which musl does not accept. Without the patch udisksd crashes on each SATA disk whose
SMART data cannot be read, QEMU's among them, and the desktop then shows no drives at all.
