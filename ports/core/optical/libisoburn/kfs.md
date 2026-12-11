## About
libisoburn is the library and program that build ISO images and burn them to disc. An ISO image
is a single file that holds the whole contents of an optical disc.

It joins two other libraries into one: [libisofs](#port-libisofs), which lays out an ISO 9660
file system, and [libburn](#port-libburn), which drives an optical drive. On top of them it
installs `xorriso`, a single program that builds, extends and burns ISO images. `xorrisofs`,
`xorrecord` and `osirrox` are its other personalities.

KDOS needs it twice:

- **To build KDOS itself.** The image step, `script/phases/70_image/110_iso.sh`, runs
  `xorriso -as mkisofs` to write `kdos.iso`, the hybrid image that boots from optical media and
  from a USB stick ([Packaging: `70_image`](../../../../docs/kdos/05-developer/how-kdos-is-built.md#packaging-70_image)).
  `kdos rebuild` checks for `xorriso` before it promises an ISO.
- **On the desktop.** [k3b](#port-k3b) runs `mkisofs` from `$PATH` to build a data image.

`build.sh` adds `mkisofs` and `genisoimage` as links to `xorriso`. Started under one of those
names, `xorriso` reads `.mkisofsrc` and takes its arguments in `mkisofs` style, so a program that
expects cdrtools' or cdrkit's command finds a compatible one.

## Flags
- `--disable-debug` — Turn off the debug build. Upstream's configure defaults to one, which adds
  `-g -pedantic -Wall -Wextra` and `-DDEBUG`. Disabling it adds `-DNDEBUG`,
  `-fexpensive-optimizations` and an `-O3` that sits in front of the tree's `CFLAGS`, so the
  tree's later `-O2` is the level that applies. The [libburn](#port-libburn) and
  [libisofs](#port-libisofs) ports pass the same switch.
- `--enable-libreadline` — Give `xorriso`'s interactive dialog mode line editing and history with
  [readline](#port-readline). The probe falls back without an error when readline is missing, so
  readline in `depends` is what keeps the feature.
- `--disable-libedit` — Do not fall back to libedit, another line-editing library, when readline
  is not found.
- `--enable-libacl` — Link [acl](#port-acl) into libisoburn and `xorriso`. POSIX ACLs are
  per-file permission lists, finer than the usual owner, group and others. The probe also defines
  a macro that no source in this package reads. Recording ACLs in an image and restoring them on
  extraction is done inside [libisofs](#port-libisofs), and comes from that port's own
  `--enable-libacl`.
- `--enable-zlib` — Link [zlib](#port-zlib), a compression library, into libisoburn and
  `xorriso`, the same way. The zisofs and gzip content filters, which compress a file inside the
  image, are libisofs's, and come from that port's own `--enable-zlib`.
- `--disable-libjte` — Build without libjte, which writes the Jigdo template and checksums of an
  image as it is made. libjte is not in the tree; libisofs is built `--disable-libjte` as well.
- `--disable-libcdio` — Drive optical drives through libburn's own Linux SCSI code rather than
  libcdio. It is upstream's default on Linux; libburn is built with the same switch.
- `--enable-external-filters` — Compile in `-external_filter`, the `xorriso` command that
  registers a program such as `bzip2` to transform file content on its way into the image. It is
  upstream's default. The command stays banned when `xorriso` runs setuid, that is, with its
  owner's rights instead of the rights of the user who started it.
- `--enable-launch-frontend` — Compile in `-launch_frontend`, which starts a front end program,
  such as the installed `xorriso-tcltk`, connected to `xorriso` over two pipes. It is upstream's
  default, and banned under setuid as well.
- `-j1` — Run the install with one job, overriding the tree's parallel `MAKEFLAGS` for that one
  invocation, as the [libburn](#port-libburn) and [libisofs](#port-libisofs) ports do; see
  [A parallel install race](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-parallel-install-race).

## Notes
What removing a library from `depends` would change differs by library:

- **readline.** The probe switches line editing off without a word when the library is missing.
  readline in `depends` is what keeps it: removing it changes the program and the build still
  succeeds.
- **acl and zlib.** ACLs and zisofs follow libisofs's build, not this one's. Removing acl or zlib
  here only drops a link.

A change to how `xorriso` lays out the volume is a change to the boot medium, so the image step
checks the result. After `limine bios-install` has run, `110_iso.sh` checks the finished image
for three things:

- an EFI system partition, which UEFI firmware boots from;
- an MBR boot signature;
- a non-empty MBR boot code area. The MBR is the first sector of a disk, which a BIOS reads to
  start booting.

It fails the build if any is missing, because `xorriso` accepts a boot option it does not
implement without an error.
