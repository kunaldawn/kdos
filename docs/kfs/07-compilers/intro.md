# Compilers

<!-- kfs:phase 31_compilers -->

A compiler is a program that turns source code into a program the computer can run. This part
covers the [phase](../../kdos/06-reference/glossary.md#phase) `31_compilers`, the stage of the
build that makes the large compilers and the language toolchains the rest of the tree is written
in. A toolchain is a compiler together with the tools and libraries it needs to produce working
programs. The phase builds:

- LLVM and clang, with their runtimes;
- a second, older LLVM kept only for Zig;
- Rust and its binding generators;
- Go, Zig, GHC (the Glasgow Haskell Compiler) and cabal-install;
- Node.js and Ruby;
- the document converters pandoc and asciidoctor, which are built with them.

LLVM is a set of libraries and tools for building compilers, and clang is the C and C++ compiler
built on it. A runtime is a support library that a compiled program links.

Read this part if you are building KDOS and want to know three things: why these ports are a
phase of their own, how they depend on one another, and why LLVM is installed twice. A
[port](../17-appendices/glossary.md#port) is one piece of software as the tree describes it.

The last section answers a different question: how far "built from source" goes. It names every
compiler in the tree that starts from a copy someone else compiled.

The package pages follow this introduction. They are grouped into chapters by
[shelf](../17-appendices/glossary.md#shelf), in the shelves' own order. Within a shelf they are in
the order [kpkgdepends]{.idx}, the dependency sorter, builds them.

## Why a phase of its own

These ports take a long time to build. Keeping them in a phase of their own means that, in a run
that writes snapshots, a failure here does not repeat the work of the phase before.

The header of the phase's package list, `script/phases/31_compilers/packages.txt`, gives the
rule:

<!-- kfs:include script/phases/31_compilers/packages.txt lines=12-21 pin=8636daec8159 -->

A port's dependency closure is the port, its dependencies, their dependencies and so on. A port
belongs here when its closure reaches one of the large compilers, and nothing in
[Part VI](../06-foundation/intro.md) does.

The split is about time. These ports take most of the hours between the
[chroot](../17-appendices/glossary.md#chroot) and `40_lang`. A
[snapshot](../17-appendices/glossary.md#snapshot) is the saved result of a completed phase, which
a later build can restore. In a run that writes snapshots, `30_foundation`'s snapshot sits in
front of these ports, so a failure here restores that snapshot instead of building the foundation
again. See
[The foundation and the compilers](../../kdos/05-developer/how-kdos-is-built.md#the-foundation-and-the-compilers-30_foundation-and-31_compilers)
for both phases, and [Snapshots](../../kdos/05-developer/build-system.md#snapshots) for when one
is written.

The phase's environment is the same as `30_foundation`'s. Its `phase.env` sets `CHROOT=1` and the
same `LD_LIBRARY_PATH`, and sources `script/env/chroot.env`, which means it reads that file's
settings as its own. Two settings in `chroot.env` matter more here than anywhere before:

- **The compiler is named.** `CC=gcc` and `CXX=g++` hold through this phase and every later one.
  These two variables tell a build which C and C++ compiler to use. clang is installed here. A
  configure script is the script a source package runs before it builds, to inspect the system
  and choose its settings, and some configure scripts put clang ahead of gcc in the list they
  search. Without the two variables, every such port would change compiler from this point on.
- **No `-sys` crate switches yet.** A crate is a Rust package. Rust's [`-sys` crates]{.idx} wrap
  C libraries, and many build a bundled copy of their library unless told to link the system
  one. The variables that make such crates link the system library instead are exported from
  `40_lang` on, never in `20_selfhost` to `31_compilers`. A recipe here that wants one sets it
  itself: the `build.sh` of `rust` and of `cargo-c` each set
  [`LIBGIT2_NO_VENDOR=1`]{.idx term="LIBGIT2_NO_VENDOR"} and `LIBSSH2_SYS_USE_PKG_CONFIG=1`.

## How the ports depend on one another

A port can be built only after the ports it depends on. The order kpkgdepends gives the phase
follows from a few dependencies:

- **LLVM comes first.** [rust](#port-rust) depends on [llvm](#port-llvm). Rust's `config.toml`
  points [`llvm-config`]{.idx} at `/usr/bin/llvm-config` and links LLVM as a shared library, so
  Rust uses the system LLVM and builds none of its own. A shared library is one that a program
  loads when it runs, instead of carrying a copy inside itself. [clang](#port-clang),
  [lld](#port-lld), [compiler-rt](#port-compiler-rt), [openmp](#port-openmp) and
  [libunwind](#port-libunwind) build on LLVM too.
- **Rust comes before most of the rest.** Three ports are Rust programs:
  [cbindgen](#port-cbindgen), [bindgen](#port-bindgen), which also needs clang's library, and
  [cargo-c](#port-cargo-c). Two more need Rust for one feature each:
  - [ruby](#port-ruby) depends on Rust because it is configured `--enable-yjit`. [YJIT]{.idx} is
    Ruby's JIT compiler, which compiles Ruby code while the program runs, and it is written in
    Rust. Ruby's `configure` checks for a working `rustc` to build it.
  - [nodejs](#port-nodejs) depends on Rust because it is configured
    `--v8-enable-temporal-support`. V8 is the JavaScript engine inside Node.js. V8's `Temporal`
    support is the `temporal_capi` crate that Node's source carries under `deps/crates`,
    compiled with cargo.
- **The Haskell chain is linear.** [ghc](#port-ghc) comes first. Then comes
  [cabal-install](#port-cabal-install), which is compiled with that GHC. Then comes
  [pandoc](#port-pandoc), which is built with both.
- **The documentation tools follow their interpreter.** [asciidoctor](#port-asciidoctor) runs on
  Ruby. [ccache-manual](#port-ccache-manual) is ccache's manual page, which ccache's own
  `generate-manpage` script renders from `doc/manual.adoc` with asciidoctor. ccache itself is a
  `30_foundation` port, so its manual page is a port of its own in the phase that first has
  asciidoctor.

The package list adds one constraint the recipes do not state. It concerns two ports with similar
names that would otherwise install the same files:

- [libunwind](#port-libunwind) is LLVM's unwinder, the library that walks back through a
  program's function calls. It is built in this phase, ahead of `40_lang`.
- `libunwind-nongnu` is a `40_lang` port. It owns `/usr/include/libunwind.h` and `libunwind.so`.

The `libunwind` package installs under a private prefix, its recipe's `_prefix` of
`/usr/lib/llvm-libunwind`. A prefix is the directory a package installs its files under. So by
the time `libunwind-nongnu` is installed, `libunwind` holds none of those paths. If it held them,
that install would be a [file conflict]{.idx}: two packages claiming the same file.

## LLVM and clang

The current LLVM series is a set of ports that all carry upstream's single `llvm-project` source
archive. Each port configures its own directory of that archive.

A triplet is the short name that describes the kind of machine a compiler produces code for. The
`llvm` port sets LLVM's host and default target to the system's own triplet. Its recipe writes
that as [`$(cc -dumpmachine)`]{.idx term="-dumpmachine"}, which asks the C compiler to print its
triplet. That is `x86_64-pc-linux-musl` since [Part V](../05-selfhost/intro.md). `compiler-rt`
builds its runtimes for the same triplet.

The package list's comments say what each port is for:

- clang and llvm serve the projects that prefer LLVM.
- `openmp` is the `libomp` runtime that `clang -fopenmp` links.
- `compiler-rt` is clang's own runtime libraries: builtins, the profile runtime for source-based
  coverage, and the UndefinedBehaviorSanitizer.

`lldb` is not here; it is a `41_system` port.

The C and C++ compiler of the system stays GCC. Nothing in the environment makes clang the default,
and a port uses clang only when its recipe asks for it.

## A second LLVM for Zig

Zig needs an older LLVM than the one the rest of the tree uses, so the phase installs a second
copy for Zig alone. This section explains why, and how the two copies stay apart.

Zig is built against one major series of LLVM. Its own CMake check, `cmake/Findllvm.cmake` in
the Zig source, refuses any `llvm-config` outside that series. (CMake is the build system Zig
uses, and `llvm-config` is the program that tells a build where LLVM is and which version it
is.) The tree's LLVM moves on with upstream, so Zig gets a [slot]{.idx term="version slot"}: a
second version of some software installed beside the tree's main one. Three ports make it up.
[llvm21](#port-llvm21), [clang21](#port-clang21) and [lld21](#port-lld21) install a second LLVM,
clang and lld under a private prefix, `/usr/lib/llvm21`, that nothing else searches. lld is the
linker from the LLVM project.

The prefix is the [recipe helper]{.idx} [`_prefix`]{.idx}, a variable the recipe defines for its
own use. It is derived from the version as `/usr/lib/llvm${version%%.*}`, so a bump to another
series moves it.

[zig](#port-zig) asks for the slot by name, in its `depends` line and on its CMake line:

<!-- kfs:include ports/core/lang/zig/build.sh lines=12-27 pin=07e1f1fe8c19 -->

Two of those settings select the slot:

- `CMAKE_PREFIX_PATH=/usr/lib/llvm21` makes Zig's `llvm-config` search look in the prefix before
  `PATH`, so it finds the slot's `llvm-config` and not the system's.
- `ZIG_STATIC_LLVM=OFF` links the slot's shared libraries, and the `zig` binary records
  `/usr/lib/llvm21/lib` as its [run path]{.idx}. A run path is a list of directories, stored in
  a program, where the system looks for that program's shared libraries.

Every other port that looks for LLVM, on `PATH` or through CMake's default search, still finds
the system one. How the slot is kept from colliding with the system LLVM, file by file, is in
[A second version beside the first](../../kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Trust and binary bootstraps

This section is for you if you want to know exactly what "built from source" covers in KDOS, and
where it stops.

Rust, Go, Zig, GHC, OpenJDK and OCaml are each written in their own language, so building one
needs a working copy of it first. That copy is the [bootstrap seed]{.idx}. KDOS builds every
shipped compiler from source, but these start from a seed that upstream compiled.

This section names every port in the tree that does, in this phase and in later ones. A seed
reaches the build in one of two ways:

- as a `source =` line in a recipe that fetches an upstream build rather than source;
- inside the source archive of a self-hosting compiler, meaning one written in its own language,
  which can carry a compiler image of its own.

The two tables below cover both. Prebuilt files that are not compilers, such as firmware or
Wine's Gecko engine, are another class. They are listed in the inventory linked at the end of
this section.

### Seeds fetched beside the source

These seeds are separate downloads that a recipe lists next to the source code.

| Port | Phase | The seed | What it builds |
|---|---|---|---|
| [rust](#port-rust) | `31_compilers` | Upstream's stage-0 `rustc`, `rust-std` and `cargo` for `x86_64-unknown-linux-musl`, three `source =` lines | The Rust compiler and cargo. The seed's date and version are the ones the Rust source names in its own `src/stage0` file |
| [go](#port-go) | `31_compilers` | Upstream's `linux-amd64` Go release, given to `make.bash` as `GOROOT_BOOTSTRAP` | The Go toolchain |
| [ghc](#port-ghc) | `31_compilers` | Upstream's statically linked GHC for Alpine, installed into the build directory and never further | Hadrian, GHC's build system, and GHC's first stage, which then compiles the second |
| [openjdk](#port-openjdk) | `42_graphics` | Adoptium's Temurin JDK for Alpine (musl), given to configure as `--with-boot-jdk` | The class library and tools of the JDK that ships |
| [kodi](#port-kodi) | `44_apps` | The Apache Groovy binary distribution and the Commons Lang and Commons Text jars | Nothing that ships: Kodi generates its Python add-on bindings with a Groovy script, and Groovy is not a port |

Rust's recipe shows the shape. The helpers name the seed's date and version, and the seed is three
more `source =` lines with three more hashes:

<!-- kfs:include ports/core/lang/rust/kpkgbuild lines=15-27 pin=eaf4a1e91ed8 -->

A `sha256 =` line holds a checksum, a fingerprint of a file's contents that changes if the file
does. The first `sha256 =` line names `rust-<version>.tar.xz`, not the URL's
`rustc-…-src.tar.xz`. The reason is how kpkg, the package tool, names what it downloads: it
saves the first source as `<name>-<version>.<ext>` whatever the URL's basename is, and a later one
under its basename (see
[Sources, and what each one becomes](../../kdos/05-developer/writing-ports.md#sources-and-what-each-one-becomes)).

Its `build.sh` copies the three archives to where Rust's bootstrap looks before it would download
them:

<!-- kfs:include ports/core/lang/rust/build.sh lines=12-15 pin=31b248894fc7 -->

### Seeds inside the source archive

These seeds need no separate download, because the compiler's own source archive carries them.

| Port | Phase | The seed | What it builds |
|---|---|---|---|
| [zig](#port-zig) | `31_compilers` | `stage1/zig1.wasm`, a WebAssembly build of the compiler | The build translates it to C with the `wasm2c` in the same directory, compiles that, and uses the result to start Zig's own bootstrap |
| [ocaml](#port-ocaml) | `40_lang` | `boot/ocamlc` and `boot/ocamllex`, bytecode images of the compiler and the lexer generator | They run on the `ocamlrun` the build compiles first, and the build compiles every compiler it installs from source |

Two archives carry precompiled code that is not a seed, and their ports keep it out of the package:

- [guile](#port-guile)'s tarball ships bytecode for its own Scheme modules under `prebuilt/`. The
  port's `build.sh` deletes every one of those `.go` files before configure, so Guile compiles
  its modules itself.
- [go](#port-go)'s source tarball carries upstream-compiled `.syso` objects for the race detector
  and the BoringCrypto module. Its `build.sh` deletes them from what it installs.

### What is built from the seeds

No seed is installed. [What is built from source](../../kdos/05-developer/writing-ports.md#what-is-built-from-source)
makes it a rule that a seed never reaches the package. What ships is what the seed built, the
`rustc`, `cargo`, `go`, `zig`, `ghc`, `java` and `ocamlc` of the packages, and everything they
compile in turn.

In this phase that is:

- [cabal-install](#port-cabal-install) and [pandoc](#port-pandoc), compiled by the packaged GHC
  from the Hackage sources their recipes vendor (see
  [vendor bundle](../17-appendices/glossary.md#vendor-bundle); Hackage is the Haskell package
  archive);
- [cbindgen](#port-cbindgen), [bindgen](#port-bindgen) and [cargo-c](#port-cargo-c), compiled by
  the packaged Rust;
- Ruby's YJIT and Node's `Temporal` support, compiled by the same Rust.

In later phases it is every Rust, Go, Haskell, Java and OCaml port in the tree. None of those has
a seed of its own; each trusts the seed of its compiler.

### What "from source" means, then

A seed is a source like any other in two ways:

- **It is pinned and stored like one.** Each seed is pinned by a `sha256 =` line in its recipe.
  A seed fetched beside the source has its own line, and one inside the source archive is
  covered by that archive's line. Each is fetched by [`make fetch`]{.idx} and kept in the
  [source archive]{.idx} under that hash (see
  [Sources and the archive](../01-preparing/sources.md)), so the build stays offline and a
  changed seed fails the checksum.
- **It does not ship.** No seed's own bytes are in the image.

It differs in one way that matters. A seed is a program nobody here compiled, and it compiles the
first stage of a compiler that is then shipped. What the seed did to that stage can be checked
only as far as the compiler's own bootstrap checks it; it cannot be read from this tree. Every
shipped Rust, Go, Haskell, Java, OCaml and Zig program is built by a compiler whose ancestry
passes through one of these seeds.

The C toolchain has an ancestor of the same kind: the compiler of the [build container]{.idx},
which compiles the [cross compiler]{.idx term="cross toolchain"} of
[Part II](../02-cross/intro.md), and through it everything after.

The complete inventory of what the tree installs without compiling it here, of which the seeds
are one class, is in
[What is not built from source](../../kdos/01-philosophy/why-kdos.md#what-is-not-built-from-source),
with the seeds under [Bootstrap seeds](../../kdos/01-philosophy/why-kdos.md#bootstrap-seeds).

## See also

- [The foundation and the compilers](../../kdos/05-developer/how-kdos-is-built.md#the-foundation-and-the-compilers-30_foundation-and-31_compilers): where both phases sit in the whole build
- [Canonical build shapes](../../kdos/05-developer/writing-ports.md#canonical-build-shapes): how a Rust, Go, Zig or Haskell port is written
- [The Haskell bundle](../../kdos/05-developer/writing-ports.md#the-haskell-bundle): how GHC, cabal-install and pandoc are built offline
- [Part VI](../06-foundation/intro.md): the phase before
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part VIII](../08-lang/intro.md): the next phase

<!-- book-nav -->
---

*Part VII. Compilers.* Previous: [Part VI. The build foundation](../06-foundation/intro.md) · [Contents](../README.md) · Next: [Part VIII. Languages](../08-lang/intro.md)
