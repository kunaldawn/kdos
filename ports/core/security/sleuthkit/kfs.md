## About

The Sleuth Kit is a library and a set of command-line tools for file-system forensics, which
means examining a disk, or a disk image (a file holding a copy of a disk), to find out what is on
it. Its tools include:

- `mmls`, which lists the partitions in a disk image;
- `fls`, which lists the files of a file system, including deleted ones;
- `icat`, which copies a file out by its metadata address;
- `tsk_recover`, `sigfind`, `fiwalk` and the rest, which build on the same library.

The Sleuth Kit never asks the kernel to mount anything. It reads the metadata straight out of the
image, so a file system too damaged for `mount` to accept still gives up its files.
[testdisk](#port-testdisk), by contrast, repairs a partition table so that the kernel can mount
it.

Images are opened through the image-format libraries the tree carries:

- raw and split raw images and devices, directly;
- E01, through [libewf](#port-libewf);
- AFF, through [afflib](#port-afflib);
- VHD and VHDX, through [libvhdi](#port-libvhdi);
- VMDK, through [libvmdk](#port-libvmdk);
- an LVM volume group inside an image, through [libvslvm](#port-libvslvm) and
  [libbfio](#port-libbfio).

## Flags

- `export CFLAGS="$CFLAGS -Wno-error"`, `export CXXFLAGS="$CXXFLAGS -Wno-error"` — Turns upstream's
  `-Werror` (in `tsk/util` and `tsk/pool`) back into warnings. `-Werror` tells the compiler to
  treat every warning as an error. `tsk/fs/tsk_fs_i.h` includes `<sys/fcntl.h>`. On musl, the C library KDOS
  uses, that header is a shim whose whole body is a `#warning` and a redirect to `<fcntl.h>`, and
  with `-Werror` that warning stops the build. Every warning is still printed. `CFLAGS` and
  `CXXFLAGS` come after automake's `AM_CXXFLAGS` on the compile line, so the `-Wno-error` wins.
- `export CPPFLAGS="$CPPFLAGS -Dlibewf_handle_read_random=libewf_handle_read_buffer_at_offset"` —
  Renames one function call at compile time. sleuthkit's `tsk/img/ewf.cpp` calls
  `libewf_handle_read_random()`, which the [libewf](#port-libewf) port does not export. The port
  has `libewf_handle_read_buffer_at_offset()`, which takes the same arguments. Without the define,
  `ewf.cpp` fails on an undeclared function.
- `--disable-java` — Builds no Java bindings or jar file. These are the JNI (Java Native
  Interface) layer that Java front ends such as Autopsy use, and there is no Autopsy port.
  The bindings' README, `bindings/java/README.txt`, says they build with Ant and download the
  jars `ivy.xml` lists, which an offline build cannot do.
- `--disable-cppunit` — Builds without the cppunit tests.
- `--with-afflib`, `--with-libbfio`, `--with-libvhdi`, `--with-libvmdk`, `--with-libvslvm`,
  `--with-libewf`, `--with-zlib` — Asks for each image-format library and zlib. configure still
  leaves one out quietly when it does not link, which is why the `config.h` check below exists.
  libvslvm is only probed when libbfio is found, because sleuthkit hands libvslvm a libbfio pool
  over its own image.
- `LDFLAGS="$LDFLAGS"`, `sigfind_LDFLAGS=` — Links every tool dynamically, with the tree's linker
  flags, against the shared `libtsk` and the shared image libraries. Both are given on `make`'s
  command line, for the build and the install alike. `tools/autotools/Makefile.am` appends
  `-static` to `LDFLAGS`, and `tools/srchtools/Makefile.am` sets `sigfind_LDFLAGS = -static`. A
  variable on the command line overrides the makefile's own assignment, so neither `-static`
  takes effect.

## Patches

- `lvm-header.patch` — Adds `tsk/pool/tsk_lvm.hpp`, the declaration of the `LVMPool` class, which `tsk/pool/lvm_pool.cpp` and `lvm_pool_compat.hpp` include. The release tarball does not carry the header, which no `Makefile.am` lists. Without the header the LVM support does not compile, and that support is built because libvslvm is found.

## Notes

`autoreconf -f -i` regenerates `configure` and every `Makefile.in` with the tree's autotools
before `configure` runs.

The loop after `configure` checks that every library was found. It reads `tsk/tsk_config.h` and
stops the build unless each of `HAVE_LIBEWF`, `HAVE_LIBAFFLIB`, `HAVE_LIBBFIO`, `HAVE_LIBVHDI`,
`HAVE_LIBVMDK`, `HAVE_LIBVSLVM`, `HAVE_LIBZ` and `HAVE_LIBSQLITE3` is defined. sqlite has no
switch at all. Without a system [sqlite](#port-sqlite), configure compiles the copy sleuthkit
bundles (`tsk/auto/sqlite3.c`). The `HAVE_LIBSQLITE3` check stops the build in that case, so
the package always uses the port's sqlite.

The last loop runs `readelf -d` over every installed file. `readelf -d` prints the section of a
program or library that names, among other things, the directories it searches for shared
libraries. The loop fails the build if any file names a directory under `/var/cache`, the build
tree. The package lint also refuses this (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
