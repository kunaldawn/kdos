## About
XZ Utils is `liblzma` and the `xz` command. kpkg rolls every package with `xz -T0`, and unpacks
`.tar.xz` sources with it. [file](#port-file), [libarchive](#port-libarchive),
[elfutils](#port-elfutils) and [gdb](#port-gdb) link the library. Before `30_foundation`, the `xz`
in use is the one
[Part III](../../../../docs/kfs/03-bootstrap/050-xz.md) built.

## Flags
- `--enable-sandbox=landlock` — stops configure when Landlock does not work; `auto` would build no
  sandbox and say nothing.

## Notes
A build with `-fsanitize=` needs `--disable-sandbox` instead. configure refuses the two together,
because `xz` could not write to standard output.
