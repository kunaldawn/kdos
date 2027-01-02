## About

PCRE2 is the Perl-compatible regular expression library. GNU `grep`, `less`, GLib, git, zsh, ripgrep
and both Qt releases match with it.

## Flags

- `${CFLAGS/-O2/-O3}` — Builds at `-O3`, as the tree does for its
  [hot libraries](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `--enable-jit` — Builds the compiler that turns a pattern into machine code, for a program that
  asks for it.
- `--enable-pcre2-16` — Builds the UTF-16 library, which Qt needs: a `QString` is UTF-16.
- `--enable-pcre2-32` — Builds the UTF-32 library, which `brltty` and rizin link.
- `--enable-pcre2grep-libz`, `--enable-pcre2grep-libbz2` — `pcre2grep` searches `.gz` and `.bz2`
  files.
- `--enable-pcre2test-libreadline` — `pcre2test` has line editing.
