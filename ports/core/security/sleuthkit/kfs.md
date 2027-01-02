## About
A library and tools that read a disk image without mounting it: `mmls` lists partitions, `fls` lists
files, deleted ones included, and `icat` copies one out. It opens E01, AFF, VHD and VMDK images and LVM
volumes through the libraries in `depends`.

## Flags
- `export CPPFLAGS="$CPPFLAGS -Dlibewf_handle_read_random=libewf_handle_read_buffer_at_offset"` — The
  [libewf](#port-libewf) port has this function under its new name only.
- `--disable-java` — The bindings download jars.
- `LDFLAGS="$LDFLAGS"`, `sigfind_LDFLAGS=` — The makefiles append `-static`. Only a value on the `make`
  command line removes it.

## Patches
- `lvm-header.patch` — Adds `tsk/pool/tsk_lvm.hpp`, which the release leaves out and the LVM support includes.

## Notes
- `-Wno-error` is needed because musl's `<sys/fcntl.h>` warns, and upstream sets `-Werror`.
- configure drops an image format without an error when its library does not link, and compiles its own
  sqlite when there is none. The loop after it stops the build.
- libvslvm is probed only when [libbfio](#port-libbfio) is found.
