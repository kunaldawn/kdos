## About
Libraries and `eu-` tools for ELF files and DWARF debug information. The kernel build, `perf`, the BPF
tools, [mesa](#port-mesa) and [qemu](#port-qemu) read ELF through its libelf.

## Flags
- `-Wno-error` — Undo the `-Werror` of its C sources.
- `-include libgen.h` — Declare musl's `basename()` before `lib/system.h` forbids the name.
- `-DFNM_EXTMATCH=0` — musl lacks this flag. `eu-elfcompress` without `--name` then finds no section, so
  name the sections.
- `--program-prefix="eu-"` — Keep the tools apart from binutils'.
- `--disable-debuginfod`, `--disable-libdebuginfod` — No fetching of debug information over the network.
- `--disable-stackprof` — Otherwise it is built whenever json-c happens to be installed.
- `--with-bzlib`, `--with-lzma`, `--with-libarchive` — Stop when a library is missing, not drop the
  feature.

## Notes
configure finds argp, fts and obstack by itself in argp-standalone, [musl-fts](#port-musl-fts) and
[musl-obstack](#port-musl-obstack), and stops without them. They are listed above it in `30_foundation`.
