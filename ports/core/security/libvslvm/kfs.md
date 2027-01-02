## About
Reads Linux LVM volumes from a disk image, and mounts them as raw files with `vslvmmount`.
[sleuthkit](#port-sleuthkit) reads file systems on them through it. It does not read snapshots, or a group
of more than one disk.

## Flags
- `--with-libbfio` — It must be the [libbfio](#port-libbfio) port. sleuthkit makes a libbfio object and
  passes it into this library, so both must use the same one.
- `--with-libcerror=no` — For this and the other `=no` switches, "no" means the copy in the source.
  Without it, configure links any installed one.

## Notes
configure drops threads, libbfio and FUSE without an error. The loop after it stops the build.
