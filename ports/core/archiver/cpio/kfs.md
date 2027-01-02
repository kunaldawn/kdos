## About
GNU cpio reads and writes cpio archives. The
[initramfs](../../../../docs/kdos/03-architecture/boot-and-init.md#the-initramfs) is one: the image
phase writes it with cpio, and [linux](#port-linux) rewrites it when a kernel is installed.

## Flags
- `--with-rmt=/usr/libexec/rmt` — builds no `rmt`, because [tar](#port-tar) owns that path and kpkgadd
  refuses a file that another package owns.
