## About
[ZLS]{.idx} is the Zig language server, which editors run for completion and diagnostics.

## Flags
- `ZIG_GLOBAL_CACHE_DIR` — Where zig looks for the unpacked dependencies.
- `--system "$ZIG_GLOBAL_CACHE_DIR/p"` — Uses only those packages and downloads none.
- `-Dpie=true` — With `pie.patch`, makes the program position-independent like the others.

## Notes
- **Bump it with [zig](#port-zig).** A ZLS release builds with the Zig release of the same number, and
  with another it reports syntax errors in correct code.
- **Copy the dependencies' hashes.** The ones in `build.sh` come from `build.zig.zon`. A bump that
  changes a dependency changes its `source =` line and its hash; otherwise zig does not find it.
