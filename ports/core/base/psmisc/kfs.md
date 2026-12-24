## About

psmisc is a small set of programs that work on running processes by name rather than by number:
`killall` signals every process of a name, `fuser` names the processes using a file or a socket,
`pstree` draws the process tree, `prtstat` prints one process's statistics and `peekfd` shows what
a process reads and writes.

## Flags

- `--disable-nls` — Builds no translated messages. KDOS is English-only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-g0` — Tells the compiler to write no debugging information. `build.sh` appends it to `CFLAGS`
  to cancel the `-g` in the hardening flags `configure.ac` sets (`HARDEN_CFLAGS`), which
  `Makefile.am` puts in `AM_CPPFLAGS`. automake places `AM_CPPFLAGS` ahead of `CFLAGS` on the
  compile line, so `-g0` comes last and wins, and the programs carry no DWARF, the format debugging
  information is stored in (see
  [Debug information](../../../../docs/kdos/05-developer/writing-ports.md#debug-information)).
  The rest of the hardening flags stay.
