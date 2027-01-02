## About

OpenCL on the graphics card: rusticl, from a second build of [mesa](#port-mesa)'s source. Mesa has it
switched off, because it needs [clang](#port-clang), which is too big for the installation medium. Add it
with `sudo kdos update install mesa-opencl`.

## Flags

- `LIBCLANG_PATH=/usr/lib/` — where `bindgen` looks for libclang.
- `RUSTC="rustc -C target-feature=-crt-static"` — Rust's default would put a private copy of musl in the library; `build.sh` checks for one.
- `-D gallium-rusticl-enable-drivers=radeonsi` — upstream's `auto` enables only ARM drivers.
- `-D gallium-drivers=iris,radeonsi,nouveau,llvmpipe,zink` — the drivers that rusticl can run on.

## Notes

- `version`, the archive and the Rust crates must be Mesa's own; `group = mesa` bumps the two together.
- The crates are linked where Mesa's wrap files name them. A bump that changes a wrap file changes the
  first lines of `build.sh`.
- Only the library and its ICD file are packaged. Everything else the build installs is Mesa's.
- rusticl offers a device only for a driver that the build enables or `RUSTICL_ENABLE` names.
  Login shells get `iris,radeonsi`; add `nouveau`, `llvmpipe` or `zink` yourself. See
  [Graphics drivers](../../../../docs/kfs/16-wiki/graphics-drivers.md#opencl).
