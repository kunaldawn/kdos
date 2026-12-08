## About
[bindgen]{.idx} lets Rust code call C and C++ libraries. It reads C and C++ headers through
libclang, the C interface to clang's parser, and writes the Rust declarations that call into
them.

This port is its command-line program, `bindgen`. It is for builds that run bindgen as a tool
rather than use it as a crate, which is a Rust library package. Those builds are the kernel's
Rust support ([linux](#port-linux)), which needs it for `CONFIG_RUST`, [mesa](#port-mesa),
[mesa-opencl](#port-mesa-opencl), [chromium](#port-chromium) and [waypipe](#port-waypipe).
Rust crates that use bindgen as a library vendor their own copy and do not need this port.

bindgen is a Rust program. cargo, Rust's build tool, builds it offline from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle).
It is built with upstream's `runtime` feature, so `libclang` is not linked into it but loaded
when `bindgen` runs. That is why [clang](#port-clang) is in `depends`.

## Flags
- `LIBCLANG_PATH=/usr/lib/` — Names the directory that clang-sys searches first for
  `libclang.so`. clang-sys is the Rust crate through which bindgen reaches libclang. With the
  `runtime` feature clang-sys's build script links nothing. The search runs when `bindgen` is
  run, and it reads the variable from the environment of that run, not from this build.
- `LIBCLANG_STATIC_PATH=/usr/lib/` — Names where clang-sys looks for `libclang.a` and the LLVM and
  clang archives for a static link. Only the `static` feature reads it. That feature is not
  enabled here, so the variable has no effect on this build.
- `-C link-arg=-lzstd` — Adds `-lzstd` to the final link, which asks the linker for the zstd
  library. Nothing in `bindgen` calls zstd, and the tree's `LDFLAGS` link with `--as-needed`,
  which drops a library no object uses. The switch therefore changes nothing in the result. The
  installed binary's `NEEDED` entries, the shared libraries it asks for when it starts, are
  `libgcc_s.so.1` and `libc.so` alone.
- `-C target-feature=-crt-static` — Links `bindgen` against
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library, dynamically.
  Rust's musl target links statically by default, and a static program cannot load `libclang.so`
  at run time; see [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).
- `-p bindgen-cli` — Builds the command-line package of the workspace, not the library alone. A
  workspace is one source tree that holds several cargo packages.
- `--no-default-features` — Drops the package's default features, so the next switch alone
  decides them. A feature is an optional part of a crate that is chosen at build time.
- `--features logging,runtime` — Lists the features to build. `logging` is for `RUST_LOG`
  diagnostics. `runtime` loads `libclang` with `dlopen`, the call that loads a shared library
  into a running program, when `bindgen` runs. These two are the package's default features,
  named explicitly.
