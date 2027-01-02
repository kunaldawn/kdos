# Compilers

<!-- kfs:phase 31_compilers -->

`31_compilers` builds the large compilers: LLVM and clang, Rust, Go, Zig, GHC with cabal-install,
Node.js and Ruby. It also builds a few programs that need them at once, such as pandoc and asciidoctor.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf). Within a shelf they are
in the order [kpkgdepends]{.idx} builds them.

## Why a phase of its own

<!-- kfs:include script/phases/31_compilers/packages.txt lines=12-21 pin=8636daec8159 -->

These ports take most of the hours before `40_lang`. When the build writes
[snapshots](../../kdos/05-developer/build-system.md#snapshots), a failure here starts again from the one
of [`30_foundation`](../06-foundation/intro.md) and does not build that phase twice.

The environment is the same as in `30_foundation`. clang is installed here, but `CC=gcc` and `CXX=g++`
keep GCC the compiler of every port that does not ask for clang.

The switches that make a Rust crate link the system's C library start in
[`40_lang`](../08-lang/intro.md#the-environment). A recipe in this phase sets its own, such as
[`LIBGIT2_NO_VENDOR=1`]{.idx term="LIBGIT2_NO_VENDOR"}.

## How the ports depend on one another

- **LLVM comes first.** [rust](#port-rust) links the system's [llvm](#port-llvm) and builds none of its
  own. [clang](#port-clang), [lld](#port-lld), [compiler-rt](#port-compiler-rt), [openmp](#port-openmp) and
  [libunwind](#port-libunwind) come from the same source archive.
- **Rust comes before [cbindgen](#port-cbindgen), [bindgen](#port-bindgen) and
  [cargo-c](#port-cargo-c)**, which are written in it. [ruby](#port-ruby) needs it for its
  [YJIT]{.idx} compiler, and [nodejs](#port-nodejs) for `Temporal`.
- **The Haskell ports are a chain:** [ghc](#port-ghc), [cabal-install](#port-cabal-install),
  [pandoc](#port-pandoc).
- **[asciidoctor](#port-asciidoctor) follows Ruby**, and [ccache-manual](#port-ccache-manual), ccache's
  manual page, follows asciidoctor.

`libunwind` here is LLVM's, and installs under `/usr/lib/llvm-libunwind`. The library most programs link
is `libunwind-nongnu`, in `40_lang`. It owns `/usr/include/libunwind.h` and `libunwind.so`, so the first
one must not install them.

## A second LLVM for Zig

Each Zig release works with one LLVM series only, and the system's LLVM is newer. So
[llvm21](#port-llvm21), [clang21](#port-clang21) and [lld21](#port-lld21) install an older series in a
[slot]{.idx term="version slot"} of its own, `/usr/lib/llvm21`, which nothing else searches.
[zig](#port-zig) asks for it by name:

<!-- kfs:include ports/core/lang/zig/build.sh lines=12-27 pin=07e1f1fe8c19 -->

`CMAKE_PREFIX_PATH`
: Find the slot's `llvm-config` before the system's.

`ZIG_STATIC_LLVM=OFF`
: Link the slot's shared libraries. The `zig` program records their directory as its [run path]{.idx}.

When you move Zig to a release that needs another series, add a slot for that series, and name it in
Zig's `depends` and `CMAKE_PREFIX_PATH`. See
[A second version beside the first](../../kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Trust and binary bootstraps

Rust, Go, Zig, GHC, OpenJDK and OCaml are each written in their own language, so building one needs a
working copy first. That copy is the [bootstrap seed]{.idx}, and the project that writes the compiler
made it. KDOS builds every compiler it ships from source, but it starts these six from a seed.

### Seeds fetched beside the source

| Port | Phase | The seed |
|---|---|---|
| [rust](#port-rust) | `31_compilers` | `rustc`, `rust-std` and `cargo` of the version that Rust's `src/stage0` names |
| [go](#port-go) | `31_compilers` | The Go release for `linux-amd64` |
| [ghc](#port-ghc) | `31_compilers` | The statically linked GHC for Alpine |
| [openjdk](#port-openjdk) | `42_graphics` | The Temurin JDK for Alpine |
| [kodi](#port-kodi) | `44_apps` | Apache Groovy and two Commons jars, which generate Kodi's Python bindings. They build no compiler |

Each is an ordinary `source =` line with its hash. Rust's recipe names three:

<!-- kfs:include ports/core/lang/rust/kpkgbuild lines=15-27 pin=eaf4a1e91ed8 -->

kpkg saves the first source as `<name>-<version>.<ext>`, whatever its address calls it, so the first hash
line names `rust-<version>.tar.xz`.

`build.sh` then puts the three archives where Rust's build looks before it would download them:

<!-- kfs:include ports/core/lang/rust/build.sh lines=12-15 pin=31b248894fc7 -->

### Seeds inside the source archive

| Port | Phase | The seed |
|---|---|---|
| [zig](#port-zig) | `31_compilers` | `stage1/zig1.wasm`, the compiler as WebAssembly, which the build translates to C |
| [ocaml](#port-ocaml) | `40_lang` | `boot/ocamlc` and `boot/ocamllex`, as bytecode |

[guile](#port-guile) and [go](#port-go) also carry compiled files in their archives, which are not seeds.
Their `build.sh` deletes them.

### What you are trusting

- **No seed is installed.** What ships is what the seed built.
- **Every seed is pinned by a hash** and kept in the [source archive]{.idx}, so the build works offline
  and a changed seed stops it (see [Sources and the archive](../01-preparing/sources.md)).
- **Nobody here compiled the seeds.** Every Rust, Go, Haskell, Java, OCaml and Zig program in KDOS comes
  from a compiler that one of them started, and you cannot check that from this tree.

The C toolchain has such an ancestor too, the compiler of the [build container]{.idx}.
[What is not built from source](../../kdos/01-philosophy/why-kdos.md#what-is-not-built-from-source) lists
everything in KDOS that was compiled elsewhere.

## See also

- [Canonical build shapes](../../kdos/05-developer/writing-ports.md#canonical-build-shapes): how a Rust, Go, Zig or Haskell port is written
- [The Haskell bundle](../../kdos/05-developer/writing-ports.md#the-haskell-bundle): how GHC and pandoc are built offline

<!-- book-nav -->
---

*Part VII. Compilers.* Previous: [Part VI. The build foundation](../06-foundation/intro.md) · [Contents](../README.md) · Next: [Part VIII. Languages](../08-lang/intro.md)
