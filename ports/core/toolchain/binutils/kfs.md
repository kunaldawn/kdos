## About
The assembler, the linker and the tools for object files. `20_selfhost` builds it before
[gcc](#port-gcc).

## Flags
- `--enable-deterministic-archives` — `ar` writes no times or owners, so a static library is the same on
  every build.
- `--without-zstd` — [zstd](#port-zstd) does not exist yet in `20_selfhost`. Keep it off in every phase.
- `tooldir=/usr` — Install no second copy under `/usr/<triple>`.

## Notes
- The sonames of `libbfd` and `libopcodes` hold the full version. Rebuild every program that links them
  after a bump.
- Open advisories are not patched: a patch changes every package's hash.
