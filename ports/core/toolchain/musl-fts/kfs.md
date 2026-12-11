## About

[fts]{.idx} is a set of C functions for walking a directory tree: `fts_open`, `fts_read` and
`fts_close`. A program that uses them gets each file in turn, with its `stat` (the file's size,
owner, times and so on) already filled in. The interface comes from BSD, and glibc has it too.
musl, the C library KDOS uses, does not provide it.

musl-fts fills that gap. It is the NetBSD implementation packaged for musl, and it installs four
things:

- the library `libfts.so`;
- the header `fts.h`;
- a `musl-fts.pc` file for pkg-config, the tool a build asks where a library is;
- the `fts(3)` manual page.

`elfutils` is the port in this phase that needs it. `libdw.so` links `libfts.so.0`, so every
program that reads DWARF, the debugging-information format, through elfutils loads it too.
`btrfs-progs`, `exfatprogs`, `libzip`, `clamav`, `dolphin` and `ft2-clone` also name it.

## Flags

- `./bootstrap.sh` — generates the `configure` script. The source is GitHub's archive of a tag,
  which has no generated `configure`. Upstream's script runs `libtoolize`, `aclocal`, `autoconf`,
  `autoheader` and `automake --add-missing` to produce it.

## Notes

`Makefile.am` installs the library, the header and the `.pc` file but not `fts.3`, the manual
page, which sits at the top of the source. `build.sh` installs it by hand.

The `man-pages` port deletes its own `fts.3` from its package, since two packages cannot own one
path. It keeps `fts_open.3`, `fts_read.3` and the rest. Each of those is one line,
`.so man3/fts.3`, which tells `man` to show that other page instead. So those pages show this
port's text, and show nothing when this package is not installed.

The package also carries a static `libfts.a`, since `configure` is not given `--disable-static`.
