# The build foundation

<!-- kfs:phase 30_foundation -->

`30_foundation` installs what every later [recipe](../17-appendices/glossary.md#recipe) builds with: the
build systems, Perl and Python, the documentation tools and the base libraries. It also installs the
system's own base, such as init and the device manager, and replaces the rest of the command line that
the bootstrap made by hand.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf). Within a shelf they are
in the order [kpkgdepends]{.idx} builds them.

## What belongs here

This phase and [`31_compilers`](../07-compilers/intro.md) together hold everything needed to rebuild KDOS
on KDOS. A port belongs here when neither it nor anything it depends on needs LLVM, Rust or another
large compiler:

<!-- kfs:include script/phases/30_foundation/packages.txt lines=12-20 pin=070fbee3dda2 -->

[`testing/phaseclosure.py`]{.idx term="phaseclosure.py"} checks the list (see
[Every phase installs exactly its list](../../kdos/05-developer/build-system.md#every-phase-installs-exactly-its-list)).

## The environment

<!-- kfs:include script/phases/30_foundation/phase.env lines=23-27 pin=8a104b58a662 -->

[`LD_LIBRARY_PATH`]{.idx} makes programs find the libraries this phase has just installed. Unlike
`20_selfhost`, the phase keeps `CC=gcc` and `CXX=g++` from `chroot.env`, so the `gcc` package of
[Part V](../05-selfhost/intro.md) compiles every port from here on.

## The pinned run

The [list](../17-appendices/glossary.md#package-list) opens with ports that are installed first, in the
order written. This is its [pinned run]{.idx}:

<!-- kfs:include script/phases/30_foundation/packages.txt lines=22-69 pin=f8262cba4212 -->

They are first because other ports use them without naming them in `depends`: a configure script calls
`pkg-config`, and a `build.sh` runs `autoreconf`, `meson` or `cmake`. What to know about the run:

- **It builds one port at a time**, even with [`--port-jobs`]{.idx}. Nothing after it starts until it is
  finished (see
  [Building a package phase by level](../../kdos/05-developer/build-system.md#building-a-package-phase-by-level)).
- **It brings its dependencies with it.** CMake needs OpenSSL, libarchive and Sphinx, so most of the
  compression and TLS libraries and the Python packaging tools are built inside the run.
- **It names ports of `20_selfhost` again**, such as `musl` and `gcc`. They are skipped unless their
  recipe has changed, and then they are rebuilt here, before anything uses them. Only a pinned run may
  name a port that an earlier phase installs.
- **[pkgconf](#port-pkgconf) is built with [muon](#port-muon)**, a Meson written in C that needs no
  `pkg-config`.

The package pages sit where their ports are built, so a library that the run pulls in comes early.

## When the environment changes

`chroot.env` is read again at every [step](../17-appendices/glossary.md#step), and two of its settings
wait for a program to be installed:

**After [ninja](#port-ninja)**, [`script/bin`]{.idx} is first on `PATH`. It holds two wrappers:

- `ninja` adds [`-j$KDOS_JOBS`]{.idx term="KDOS_JOBS"} to a call that gives no job count. When the build
  shares one pool of jobs between ports, it uses that pool instead.
- `meson` adds [`--wrap-mode=nodownload`]{.idx}, so that a missing subproject fails by name instead of
  trying the network.

**After [ccache](#port-ccache)**, every CMake project is compiled through the
[compiler cache](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache) in
[`build/ccache`]{.idx}. `KDOS_CCACHE=0` turns it off.

## What the phase provides

These groups go by use and cut across the shelves.

**Build systems and helpers.** make, `file`, pkgconf, libtool, autoconf, automake, bison, flex, CMake,
Meson and Ninja are in the pinned run. Then come ccache, [intltool](#port-intltool),
[itstool](#port-itstool), the assemblers [yasm](#port-yasm) and [nasm](#port-nasm), [swig](#port-swig),
[gperf](#port-gperf), [elfutils](#port-elfutils) and [patchelf](#port-patchelf).

**Languages.** [perl](#port-perl) and [python3](#port-python3), with the modules that build other
modules, Jinja2 and Sphinx. [lua](#port-lua) 5.5 and [lua54](#port-lua54) 5.4 are installed side by side.

**Documentation tools.** [texinfo](#port-texinfo), [mandoc](#port-mandoc), [help2man](#port-help2man),
[doxygen](#port-doxygen), [asciidoc](#port-asciidoc), [xmlto](#port-xmlto), [scdoc](#port-scdoc) and the
DocBook files. Some builds fail without one of them, not only their manuals.

**The system's base.**

- [sysvinit](#port-sysvinit) is PID 1, and [eudev](#port-eudev) is the device manager.
- [util-linux](#port-util-linux), [kmod](#port-kmod) and [shadow](#port-shadow) hold the system and
  account tools.
- [utmps](#port-utmps) records logins, because
  [musl's own functions do not](../../kdos/03-architecture/boot-and-init.md#login-records). coreutils,
  sysvinit, util-linux and shadow are built against it.
- [ca-certificates](#port-ca-certificates) holds the certificates that TLS programs trust.

**The command line.** The phase builds coreutils, grep, bash, make, [patch](#port-patch),
[findutils](#port-findutils), [sed](#port-sed), [gzip](#port-gzip) and xz as full ports, over the
bootstrap's copies. [which](#port-which), [less](#port-less) and [bc](#port-bc) are new. See
[The base userland](../../kdos/03-architecture/packaging.md#the-base-userland).

**What musl leaves out.** []{.idx term="musl shims"}Some ports expect functions that only glibc has.
These supply them:

| Port | What it supplies |
|---|---|
| [libintl](#port-libintl) | The gettext library |
| [argp-standalone](#port-argp-standalone) | `argp`, which parses a command line |
| [musl-fts](#port-musl-fts) | `fts(3)`, which walks a directory tree |
| [musl-obstack](#port-musl-obstack) | The `obstack` allocator |
| [musl-rpmatch](#port-musl-rpmatch) | `rpmatch(3)`, which reads a yes or no |
| [musl-utils](#port-musl-utils) | The programs `getconf`, `getent` and `iconv` |

**Libraries.** Compression (bzip2, xz, lz4, zstd, LZO, Brotli, libarchive), OpenSSL, networking (curl,
nghttp2, ngtcp2, nghttp3, libssh2, libuv, c-ares), XML and text (Expat, libxml2, libxslt, libyaml, PCRE2,
ICU), and SQLite and gdbm. [openssl3](#port-openssl3) is a
[second version beside the first](../../kdos/05-developer/writing-ports.md#a-second-version-beside-the-first),
for programs that need the older one to run.

**Version control.** [git](#port-git), and [libgit2](#port-libgit2), which cargo and the Rust ports link.

## When the phase is over

Every program the bootstrap installed is now a package, except kpkg and kinstall, which follow in
`41_system`. The tree can build a C, C++ or Fortran project with any of the common build systems. LLVM,
Rust, Go and Haskell come next.

With `--snapshot`, the build saves the tree here. A failure among the compilers then starts again from
this point (see [Snapshots](../../kdos/05-developer/build-system.md#snapshots)).

## See also

- [The foundation and the compilers](../../kdos/05-developer/how-kdos-is-built.md#the-foundation-and-the-compilers-30_foundation-and-31_compilers): both phases in the whole build
- [Package lists](../../kdos/05-developer/build-system.md#package-lists): how a list is written

<!-- book-nav -->
---

*Part VI. The build foundation.* Previous: [Part V. Self-hosting](../05-selfhost/intro.md) · [Contents](../README.md) · Next: [Part VII. Compilers](../07-compilers/intro.md)
