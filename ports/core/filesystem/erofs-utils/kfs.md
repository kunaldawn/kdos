## About

erofs-utils builds and inspects [EROFS]{.idx} images. EROFS is the compressed read-only
filesystem the kernel mounts directly. `mkfs.erofs` makes an image, `fsck.erofs` checks and
extracts one, and `dump.erofs` prints its layout.

KDOS needs it because every KDOS [pack]{.idx} is an EROFS image with its metadata, icon and
signatures appended. `kdos-pack` makes the image by running `mkfs.erofs -zzstd -b 4096` with a
fixed timestamp, owner and UUID, so that a pack depends only on its inputs; see
[Reproducibility](../../../../docs/kdos/03-architecture/packs-and-boxes.md#reproducibility).
`script/phases/70_image/100_packs.sh` runs it the same way for the root-filesystem pack when
`KDOS_PACK_KDOS=1` asks for one. The
[kdos-pack](#port-kdos-pack) and [kdos-packd](#port-kdos-packd) ports depend on this one.

## Flags

- `autoreconf -f -i -s` — Generates the build system. The source is a git snapshot from
  kernel.org with `configure.ac` but no `configure`, so this has to run first.
- `--sbindir=/usr/sbin` — Where `mount.erofs` goes. It is the default for `--prefix=/usr`, named
  here. `mkfs.erofs`, `fsck.erofs` and `dump.erofs` install into `/usr/bin`.
- `--enable-lz4`, `--enable-lzma` — Build LZ4 and LZMA compression, from [lz4](#port-lz4) and
  [xz](#port-xz). Both default to `auto`, which would build them only when the library is found.
- `--with-libzstd` — Builds zstd compression, from [zstd](#port-zstd). It also makes a missing
  libzstd a configure error, where the default, `auto`, would build without it. A pack's image is
  compressed with zstd (`-zzstd`); a `mkfs.erofs` without zstd refuses that compressor and no pack
  can be built.
- `--with-zlib` — Uses [zlib](#port-zlib) to inflate DEFLATE data, so the tools can read a
  DEFLATE-compressed image and `mkfs.erofs` can take a gzip-compressed tar as input. Named, the
  switch makes a missing zlib a configure error where the default, `auto`, would build without it.
  DEFLATE compression itself is erofs-utils' own code and is built either way.
- `--enable-multithreading` — Compresses with several threads. It is upstream's default.
- `--without-xxhash`, `--without-libcurl`, `--without-openssl`, `--without-libxml2`,
  `--without-json-c`, `--without-libnl3` — Link none of these libraries. Each defaults to
  `auto`: without the switch configure links the library whenever an earlier port has installed
  it, and the package then needs a library its `depends` line does not name. What each library
  is for: libcurl and json-c are what the OCI registry input needs, and libcurl, OpenSSL and
  libxml2 what S3 image generation needs; both features are off unless asked for
  (`--enable-oci`, `--enable-s3`). libnl3 is the generic-netlink library of the NBD backend.
  Without libxxhash erofs-utils compiles its own copy of the hash.
- `--without-uuid` — Builds without util-linux's libuuid, which upstream's default requires.
  Without the switch configure stops when pkg-config finds no `uuid`, and `depends` does not name
  [util-linux](#port-util-linux). With it, erofs-utils generates a UUID with
  `getrandom` and parses one given with `-U` by its own code, so `kdos-pack`'s fixed UUID works
  the same.
- `--without-selinux` — Builds no SELinux file labelling. No libselinux port exists. It is
  upstream's default.
- `--disable-fuse` — Builds no `erofsfuse`, which mounts an image in user space through FUSE.
  KDOS does not use it: `kdos-packd` mounts packs with the kernel's EROFS driver, from the pack
  file directly or through a loop device. It is upstream's default.
