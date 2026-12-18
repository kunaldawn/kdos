## About
[ouch]{.idx} is a command-line tool that compresses and decompresses files in many formats with
one command. `ouch compress`, `ouch decompress` and `ouch list` choose the format from the file
name. It handles tar, zip, 7z, gzip, bzip2, bzip3, xz, lzma, lzip, lz4, zstd, brotli and snappy.
For rar it only decompresses and lists, because RAR's licence allows no more.

ouch is a Rust program, built with cargo, Rust's build tool, from its vendor bundle: an archive of
the Rust libraries (crates) it depends on, made in advance so that the build needs no network. The
bundle is the second `sha256 =` line of the recipe (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The build uses upstream's default features, which include `unrar` and `bzip3`. Each of those
compiles a C or C++ library carried inside its crate, so both formats are part of the binary.
That is why the binary links `libstdc++`, the C++ standard library. Neither of the two carried
libraries is a port of its own.

## Flags
- `-C target-feature=-crt-static` — link against musl, the C library, dynamically: as a shared
  library loaded when the program starts, not as a copy inside the program. This is the rule for
  every cargo build in the tree (see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)). Here it is also what lets the
  build run at all. The `libbzip3-sys` crate's build script generates its bindings with bindgen,
  which loads `libclang` at build time, and a statically linked musl program cannot load a shared
  library. [clang](#port-clang) is in `depends` for the same reason.
- `LIBCLANG_PATH=/usr/lib` — the directory where bindgen's `clang-sys` looks for `libclang.so`.
  With it set, `clang-sys` does not have to search.
- `OUCH_ARTIFACTS_FOLDER="$PWD/artifacts"` — a variable read by ouch's `build.rs`, the script cargo
  runs before it compiles the program. When it is set, `build.rs` writes the manual pages and the
  shell completions into that directory, and `build.sh` then installs them. When it is unset, the
  build writes neither.

## Notes
ouch's zstd support links the system library and does not carry a copy of its own. From `40_lang`
on, the tree exports `ZSTD_SYS_USE_PKG_CONFIG=1`. That variable makes the `zstd-sys` crate find
[zstd](#port-zstd) through pkg-config instead of compiling its own copy (see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).

The `readelf` line after `cargo build` checks that the binary needs `libzstd.so.1`. If a crate
falls back to its own copy, the build fails at that line and no such binary is shipped.
