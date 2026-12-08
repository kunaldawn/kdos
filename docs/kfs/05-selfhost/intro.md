# Self-hosting

<!-- kfs:phase 20_selfhost -->

This part is for you if you are following the build past the bootstrap, or if you want to know
where the compiler on a KDOS machine came from. It covers `20_selfhost`. A
[phase](../17-appendices/glossary.md#phase) is one stage of the build, and this is the first one
that runs inside the [chroot]{.idx}, a directory that the build treats as the root of the file
system. It is also the first phase in which [kpkg]{.idx}, the KDOS package manager, builds
anything.

The phase's list is short:

- the fortify headers;
- tar;
- the C library;
- zlib;
- the assembler and linker;
- the compiler;
- the few tools their builds run.

The C library is the library that C programs call for basic services such as reading files and
allocating memory. KDOS uses the one named musl. The fortify headers wrap musl's string and I/O
functions with checks against the size of the destination, so an overrun stops the program
instead of writing past the end.

Most of the entries are ports rebuilt over the files [Part III](../03-bootstrap/intro.md)
installed by hand. A [port](../17-appendices/glossary.md#port) is one piece of software as the
tree describes it: a directory that holds the files kpkg builds it from. Three of the listed
ports have no bootstrap step and arrive here for the first time: fortify-headers, zlib and m4.

This introduction explains:

- what the phase sets out to do;
- the environment it runs in;
- why its list holds these ports, and in this order;
- how the compiler's name changes on the way;
- what the `gcc` package's install hook clears away at the end.

The package pages follow. They are grouped into chapters by
[shelf](../17-appendices/glossary.md#shelf), the subject directory a port is filed under, in the
shelves' own order. Within a shelf they come in the order [kpkgdepends]{.idx} builds them;
`kpkgdepends` is the tool that puts a list of ports into dependency order.

## What self-hosting means here

When [Part III](../03-bootstrap/intro.md) ends, the root already holds a native GCC: it runs on
KDOS and produces programs for KDOS. But that compiler was not compiled on KDOS. It was compiled
in the build container by the cross compiler of [Part II](../02-cross/intro.md), and so were the
musl and binutils beside it. A cross compiler runs on one system and produces programs for
another. binutils is the package that holds the assembler and the linker.

This phase uses the bootstrap compiler, running inside the chroot, to compile musl, binutils and
GCC again from their ports. When the phase ends, every later phase uses a C library, an
assembler, a linker and a compiler that were compiled on KDOS, inside KDOS. No file of theirs
came out of the container. That is what the book means by [self-hosting]{.idx}. For how this
compares with the way other distributions produce their toolchains, see
[How KDOS differs](../../kdos/01-philosophy/how-kdos-differs.md#self-hosting).

Two limits are worth knowing exactly:

- The [gcc](#port-gcc) port passes `--disable-bootstrap`. With that flag, GCC's build compiles
  the compiler once, with the compiler it finds. Without it, the build would compile the compiler
  three times and compare the last two stages. The packaged GCC is therefore the output of the
  bootstrap GCC, not of itself.
- No phase compiles that GCC again unless something forces it. `30_foundation` names `gcc` again,
  but kpkg skips a port that is installed from an [unchanged recipe]{.idx term="recipe hash"} (see
  [Deciding: resolution and the recipe hash](../04-chroot/kpkg-install.md#deciding-resolution-and-the-recipe-hash)).
  A recipe is the file that describes a port. What the packaged GCC does compile is every port
  from `30_foundation` on.

## Ownership

The phase has a second job, which matters as much as the first: it makes packages the owners of
files that the bootstrap installed by hand.

Nothing the bootstrap installed belongs to a package. The package database has no entry for
`/usr/lib/libc.so` or `/usr/bin/gcc`, so nothing could upgrade, verify or remove them.

kpkg has a rule for this case. When it installs a package over a path that no package claims, it
does not refuse the path. It [adopts]{.idx term="path adoption"} it, and the path enters the new
package's [manifest]{.idx}, the list of files the package owns (see
[Who owns a file](../../kdos/03-architecture/packaging.md#who-owns-a-file) and
[Adopting: kpkgadd](../04-chroot/kpkg-install.md#adopting-kpkgadd)). Each port of this phase
turns a set of hand-installed files into package files in this way. `30_foundation` does the same
for the rest of the bootstrap's programs;
[What the bootstrap leaves](../03-bootstrap/what-you-have.md) lists them.

Adoption covers only a path the port installs again. A bootstrap file that the port does not
install stays unowned for good. This has two consequences:

- The bootstrap's binutils and GCC steps delete the
  [libtool archives]{.idx term="libtool archive"} and the `libstdc++` debugger script they
  install. A libtool archive is a `.la` file, a text file that describes a library to the
  libtool build tool. These are files no package will ever claim.
- The `gcc` package carries the install hook described [below](#what-the-gcc-hook-removes).

## The environment

Every step of the phase runs [`kpkg install <port>`]{.idx term="kpkg install"} in the chroot. The
command builds one port and installs the package it produces. Each step runs with this
environment loaded, from [`script/phases/20_selfhost/phase.env`]{.idx term="phase.env"}:

<!-- kfs:include script/phases/20_selfhost/phase.env lines=23-29 pin=c28d63f18d12 -->

[`CHROOT=1`]{.idx term="CHROOT"} makes the orchestrator, the program that runs the phases, run
this phase's steps through the chroot wrapper. The orchestrator reads it from the file's own
text, which is why it is set here and not in the shared file (see
[The phase environment](../../kdos/05-developer/build-system.md#the-phase-environment)).

[`script/env/chroot.env`]{.idx term="chroot.env"} is the environment every chroot phase shares.
It is described in [Entering the chroot](../04-chroot/entering.md#the-phase-environment). Several
of its lines do nothing yet in this phase, because what they wait for is not installed:

- The `ninja` and `meson` wrappers in `script/bin` go on `PATH` only once `/usr/bin/ninja` exists.
  [ninja](#port-ninja) is a `30_foundation` port.
- The [compiler cache]{.idx term="ccache"} is switched on only once `/usr/bin/ccache` exists,
  which is also `30_foundation`'s doing, so nothing here is cached. Until then the file sets
  [`CCACHE_DISABLE=1`]{.idx term="CCACHE_DISABLE"}.
- The switches that make Rust [`-sys` crates]{.idx} link the system library are exported only
  from `40_lang` on. A `-sys` crate is a Rust package that binds a C library. `chroot.env` can
  tell which phase it is in because it reads the path of the `phase.env` that sourced it.

The release flags themselves do apply. Every port of this phase is compiled with the
[`CFLAGS`]{.idx}, [`CXXFLAGS`]{.idx} and [`LDFLAGS`]{.idx} of
[]{.idx term="release flags"}[the release flags](../../kdos/05-developer/writing-ports.md#the-release-flags).
[fortify-headers](#port-fortify-headers) comes first so that
[`-D_FORTIFY_SOURCE=2`]{.idx term="_FORTIFY_SOURCE"} has the headers it needs from the second
port on.

The last line is the one this phase adds. To see why, look at what `chroot.env` sets:

- It names the compiler outright, [`CC=gcc`]{.idx term="CC"} and [`CXX=g++`]{.idx term="CXX"}, so
  that no configure script can switch to clang once clang is installed. A configure script is the
  script a source tree runs before its build to inspect the system and choose its settings.
- It sets [`ac_cv_prog_cxx_cxx11`]{.idx term="ac_cv_prog_cxx_cxx11"} to empty, which tells an
  autoconf configure that the C++ compiler needs no extra option.

This phase is building that compiler, with only the bootstrap GCC installed. So it unsets all
three, and each configure finds its own compiler and chooses its own C++ mode.

## The list and its order

The phase's whole list is one file:

<!-- kfs:include script/phases/20_selfhost/packages.txt -->

[kdosbuild]{.idx} hands the list to `kpkgdepends`, which orders it. It takes each name in turn
and puts the ports that name depends on ahead of it. Each port in that order is then one
`kpkg install` step. A port already installed from an unchanged recipe is skipped when its step
comes.

Ports come in that the list never names:

- [xxhash](#port-xxhash) comes in ahead of binutils.
- [gmp](#port-gmp), [mpfr](#port-mpfr) and [mpc](#port-mpc) come in because GCC links them. gawk
  depends on GMP and MPFR as well, so those two arrive ahead of gawk, and MPC follows them just
  before GCC. No phase's list names any of them, so this phase is the only one that installs
  them.
- [ncurses](#port-ncurses) and [readline](#port-readline) come in ahead of gawk the same way, and
  `30_foundation` names them again.

`20_selfhost` is the one package phase that the rule
[every phase installs exactly its list](../../kdos/05-developer/build-system.md#every-phase-installs-exactly-its-list)
does not hold to.

What each listed port is to the phase:

| Port | Why it is here |
|---|---|
| [fortify-headers](#port-fortify-headers) | The checking wrappers in `/usr/include/fortify` that the release flags compile every later port against. A port built before them is built unchecked |
| [tar](#port-tar) | kpkg runs `tar` to unpack every later source, to pack every package and to install it, so it is the first of the bootstrap's programs to become a package |
| [musl](#port-musl) | The C library, rebuilt natively with `--enable-optimize`, and with the do-nothing `ldconfig` script that install scripts call |
| [zlib](#port-zlib) | Linked by binutils and GCC, both of which are configured `--with-system-zlib` |
| [binutils](#port-binutils) | The assembler and linker, native to the new triplet and installed with `tooldir=/usr` |
| [diffutils](#port-diffutils), [m4](#port-m4), [gawk](#port-gawk) | Tools the GMP and GCC builds run: GMP's configure asks for `m4`, GCC's makefiles run `$(AWK)` scripts, and its `move-if-change` compares files with `cmp` |
| [gcc](#port-gcc) | The C, C++ and Fortran compiler that every later phase uses |

The bootstrap built `diffutils` and `gawk` as well, and it configured `gawk` `--without-readline`
and `--without-mpfr`. Here both become packages compiled with the release flags. `gawk` is
configured `--with-mpfr` and `--with-readline`, which is why GMP, MPFR and readline come in ahead
of it. The rest of the bootstrap's userland, the programs that run outside the kernel, waits for
`30_foundation`.

## The triplet changes

A triplet is the name that says which kind of machine, operating system and C library a compiler
or a program is built for. The name changes in this phase, and the change decides which of the
bootstrap's files get replaced.

The bootstrap's tools were built for a [target]{.idx term="target triplet"} the build names
itself. `script/env/host.env` sets
[`KDOS_TARGET=x86_64-kdos-linux-musl`]{.idx term="KDOS_TARGET"}, and the bootstrap compiles with
the tools of that name. The binutils and GCC steps of Part III installed copies of themselves
under that name too:

- target-named drivers such as `/usr/bin/x86_64-kdos-linux-musl-gcc`;
- a tool directory `/usr/x86_64-kdos-linux-musl`;
- GCC's private tree `/usr/lib/gcc/x86_64-kdos-linux-musl`.

The ports of this phase pass no `--build`, `--host` or `--target`. Their configure scripts ask
the source's own [`config.guess`]{.idx} instead. On an x86_64 Linux machine that script prints
`x86_64-pc-linux-` followed by the C library it detects, here `musl`. Every package from here on
is native to [x86_64-pc-linux-musl]{.idx}. The configure logs of binutils and GCC in this phase
say

```text
checking build system type... x86_64-pc-linux-musl
checking host system type... x86_64-pc-linux-musl
```

The packaged compiler keeps its private files in `/usr/lib/gcc/x86_64-pc-linux-musl` and answers
[`gcc -dumpmachine`]{.idx term="-dumpmachine"} with that name. The LLVM ports of
[Part VII](../07-compilers/intro.md) take their default target from the same answer,
`$(cc -dumpmachine)`.

The new name has a consequence for ownership. The packaged GCC writes `/usr/bin/gcc`,
`/usr/lib/libstdc++.so` and the other shared names over the bootstrap's files and adopts them.
But nothing it installs carries the old name, so the bootstrap's target-named trees are never
adopted and never replaced.

## What the gcc hook removes

The bootstrap compiler's files that adoption cannot reach are removed by a script instead. The
[gcc](#port-gcc) port is the one port of the phase with an [install hook]{.idx}. It is a
[`postinstall.sh`]{.idx} beside the recipe, which travels inside the package and runs each time
the package is installed (see
[postinstall.sh](../../kdos/05-developer/writing-ports.md#postinstallsh)):

<!-- kfs:include ports/core/toolchain/gcc/postinstall.sh -->

The hook deletes:

- the bootstrap compiler's private tree;
- its binutils tool directory;
- the C++ headers it kept under its own name;
- every target-named program in `/usr/bin`;
- the `gccinstall.info` manual.

No package owns any of it, so without the hook a second toolchain would stay in the root for good
and reach the image.

The hook works on [`PKG_ROOT`]{.idx}, the root [kpkgadd]{.idx} is installing into. `rm -f` and
`rm -rf` pass over a path that does not exist, so on every later install of `gcc` the hook finds
nothing and changes nothing.

`$version` in the hook is the recipe's `version`. kpkg writes the recipe's metadata, `name` and
`version` among it, at the head of the hook it puts into the package. The C++ header path
therefore names the version being installed. It matches the bootstrap's because `100_gcc.sh`
takes its source and version from the same port (see
[How a step finds its source](../03-bootstrap/intro.md#how-a-step-finds-its-source)).

## When the phase is over

The tree that `20_selfhost` leaves has:

- a package database with the phase's ports in it;
- a compiler and C library that are packages;
- no file with [`x86_64-kdos-linux-musl`]{.idx} in its path.

Everything else the bootstrap installed is still unowned:

- the minimal builds of bash, coreutils, grep, sed, findutils, patch, make, xz and gzip;
- the Linux API headers, which the `linux` port of `60_kernel` takes over;
- kpkg and kinstall, the package manager and the installer, which no phase's list names.

[Part VI](../06-foundation/intro.md) rebuilds the userland as full ports before anything needs
what the bootstrap left out.

A run can also save the tree at this point. In a run that writes snapshots, one given
`--snapshot` or with snapshot writing switched on in the startup picker, the phase archives `fs`
as its [snapshot]{.idx} when it ends, so a later failure can restart from this tree. A run writes
none otherwise (see [Snapshots](../../kdos/05-developer/build-system.md#snapshots)).

## See also

- [The toolchain rebuilt as packages](../../kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost): where this phase sits in the whole journey
- [What the bootstrap leaves](../03-bootstrap/what-you-have.md): the tree this phase starts from
- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): the steps every port below goes through
- [GCC](../03-bootstrap/100-gcc.md), [binutils](../03-bootstrap/090-binutils.md) and [musl](../03-bootstrap/020-musl-libc.md): the bootstrap builds these ports replace
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part VI](../06-foundation/intro.md): the next phase

<!-- book-nav -->
---

*Part V. Self-hosting.* Previous: [32. Anatomy of a kpkg install](../04-chroot/kpkg-install.md) · [Contents](../README.md) · Next: [Part VI. The build foundation](../06-foundation/intro.md)
