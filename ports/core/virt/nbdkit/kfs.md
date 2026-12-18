## About

nbdkit is a Network Block Device (NBD) server. NBD is a protocol that lets one program use a disk
that another program serves over a network. nbdkit is built from plugins and filters. Each plugin
is a source of disk data: a file, memory, a URL, an SSH or NFS path, or a disk image built on the
fly. Filters are stacked over the plugins.

In KDOS [libvirt](#port-libvirt) runs it to serve network disks to guests, the virtual machines
it manages.

`configure`, the script that prepares the build, builds most plugins and filters whenever it
finds their library. When it does not find one it only warns, even for a switch given as
`--with`. For that reason `build.sh` names nearly every switch. Those turned off stay off
whatever the build root holds, and the libraries of those turned on are in `depends`.

## Flags

- `--disable-valgrind` — Do not compile in Valgrind's client request. With it the server checks
  whether it runs under Valgrind, a tool that finds memory errors, and then keeps plugins loaded
  at exit so Valgrind's reports can name their functions.
- `--disable-probes` — Leave out the USDT tracing probes, which are marked points in a program
  that a tracing tool can watch. They need `sys/sdt.h` from systemtap, which is not a port, and
  configure turns them on by default on Linux.
- `--disable-perl`, `--disable-python`, `--disable-ocaml`, `--disable-rust`, `--disable-tcl`,
  `--disable-lua`, `--disable-golang` — Leave out all of the language plugins. Each one embeds
  an interpreter or a runtime so that plugins can be written in that language.
- `--disable-torrent` — Leave out the BitTorrent plugin, which links libtorrent-rasterbar. It is
  off so that library does not end up beneath libvirt.
- `--disable-vram` — Leave out the plugin that serves a disk from a graphics card's memory
  through OpenCL.
- `--disable-vddk` — Leave out the VMware VDDK plugin, which loads VMware's proprietary library
  at run time.
- `--disable-libguestfs-tests`, `--without-libguestfs` — Do not use libguestfs, which is not a
  port. nbdkit would use it for the test suite and for the guestfs plugin.
- `--enable-linuxdisk` — Build the plugin that makes an ext2 disk image from a directory. It runs
  `mke2fs -d` from [e2fsprogs](#port-e2fsprogs) to do so.
- `--with-gnutls` — Provide TLS, the encryption for network connections, through GnuTLS.
- `--with-iconv` — Use iconv, the interface for converting text between character encodings,
  which on musl is part of the C library. The `floppy` plugin converts file names with it when it
  writes the long names of a FAT image.
- `--with-curl`, `--with-ssh`, `--with-nfs`, `--with-iso` — Build four plugins. They serve a disk
  from a URL that curl can fetch, from an SSH server (libssh), from an NFS export (libnfs), and
  from an ISO image made from a directory, which runs `xorriso` from
  [libisoburn](#port-libisoburn).
- `--with-zlib`, `--with-bzip2`, `--with-liblzma` — Build the filters that serve a gzip-, bzip2-,
  xz- or lzip-compressed image. zlib also handles the deflate clusters of the `qcow2dec` filter.
- `--with-libzstd` — Provide `allocator=zstd`, with which the `memory` and `data` plugins keep
  their disk compressed in RAM, and the zstd clusters of `qcow2dec`.
- `--without-zlib-ng` — Decompress `qcow2dec`'s deflate clusters with zlib rather than zlib-ng.
- `--with-libnbd` — Build the `nbd` plugin, which proxies another NBD server through
  [libnbd](#port-libnbd).
- `--with-ext2` — Build the `ext2` filter, which serves one file from inside an ext2, ext3 or
  ext4 image, through e2fsprogs' `libext2fs`.
- `--with-manpages` — Build the manual pages. They are written in POD, perl's documentation
  format, and perl converts them.
- `--without-libvirt` — Leave out the libvirt plugin. libvirt's own nbdkit backend runs this
  server, and linking the two in both directions is a dependency cycle: each would have to be
  built before the other.
- `--without-libblkio`, `--without-selinux` — Do not use libblkio or SELinux, neither of which is
  a port.
- `--with-bash-completions` — Install the bash completions, into the directory that
  [bash-completion](#port-bash-completion)'s pkg-config file names.
