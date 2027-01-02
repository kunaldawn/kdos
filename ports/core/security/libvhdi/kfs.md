## About
Reads Microsoft's VHD and VHDX disk images, and mounts one as a raw file with `vhdimount`.
[sleuthkit](#port-sleuthkit) opens such images through it.

## Flags
- `--with-libbfio` — Use the [libbfio](#port-libbfio) port, which sleuthkit uses too.
- `--with-libcerror=no` — For this and the other `=no` switches, "no" means the copy in the source.
  Without it, configure links any installed one.

## Notes
configure drops threads, libbfio and FUSE without an error. The loop after it stops the build.
