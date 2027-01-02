## About
[ouch]{.idx} compresses and decompresses many formats with one command, and picks the format by the
file name. It reads RAR but does not write it, because the licence forbids it. The RAR and bzip3
libraries are compiled into the program.

## Flags
- `-C target-feature=-crt-static` — the usual rule for cargo, and needed here to build at all: bindgen
  loads `libclang` at build time, which a static program cannot do.
- `OUCH_ARTIFACTS_FOLDER="$PWD/artifacts"` — without it the build writes no manual pages and no shell
  completions.

## Notes
The `readelf` line fails the build when the program does not link the system's `libzstd`, which means
that a crate has compiled its own copy.
