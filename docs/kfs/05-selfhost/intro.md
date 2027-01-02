# Self-hosting

<!-- kfs:phase 20_selfhost -->

`20_selfhost` is the first [phase](../17-appendices/glossary.md#phase) that runs inside the
[chroot]{.idx}, and the first in which [kpkg]{.idx} builds [ports](../17-appendices/glossary.md#port).
It builds the C library, the assembler, the linker and the compiler again, this time on KDOS.

The package pages follow this chapter, grouped by [shelf](../17-appendices/glossary.md#shelf). Within a
shelf they are in the order [kpkgdepends]{.idx} builds them.

## What self-hosting means here

The tools of [Part III](../03-bootstrap/intro.md) run on KDOS, but the container's cross compiler made
them. This phase uses them to compile musl, binutils and GCC once more. Every later port is built
by tools that were themselves compiled on KDOS. This book calls that [self-hosting]{.idx}
(see [How KDOS differs](../../kdos/01-philosophy/how-kdos-differs.md#self-hosting)).

It has one limit. The [gcc](#port-gcc) port passes `--disable-bootstrap`, so the compiler is compiled
once, by the bootstrap GCC, and not three times by itself. No later phase compiles it again unless its
recipe changes.

## Ownership

The phase also turns files into packages. No package owns what the bootstrap installed, so nothing could
update, check or remove it. When kpkg installs a package over a path that nobody owns, it
[adopts]{.idx term="path adoption"} the path (see
[Who owns a file](../../kdos/03-architecture/packaging.md#who-owns-a-file)).

A bootstrap file that the port does not install again stays unowned. The bootstrap steps delete most
such files themselves, and the [gcc hook](#what-the-gcc-hook-removes) deletes the rest.

## The environment

Every step runs [`kpkg install <port>`]{.idx term="kpkg install"} with the settings of
[`phase.env`]{.idx}:

<!-- kfs:include script/phases/20_selfhost/phase.env lines=23-29 pin=c28d63f18d12 -->

[`script/env/chroot.env`]{.idx term="chroot.env"} is the
[environment every chroot phase shares](../04-chroot/entering.md#the-phase-environment). It sets the
[release flags](../../kdos/05-developer/writing-ports.md#the-release-flags), and it names `gcc` and `g++`
as the compilers, so that no port picks clang later.

The last line takes those names back for this phase only. The phase is building that compiler, so each
configure script finds the one that is there, and tests for itself which C++ option it needs.

## The list and its order

<!-- kfs:include script/phases/20_selfhost/packages.txt -->

[kdosbuild]{.idx} gives the list to `kpkgdepends`, which puts each port's dependencies ahead of it. Each
port is then one step, and a port already installed from the same recipe is skipped.

| Port | Why it is here |
|---|---|
| [fortify-headers](#port-fortify-headers) | The checks that [`-D_FORTIFY_SOURCE=2`]{.idx term="_FORTIFY_SOURCE"} turns on. It is first, because a port built before it has none |
| [tar](#port-tar) | kpkg runs it for every source and every package |
| [musl](#port-musl) | The C library |
| [zlib](#port-zlib) | binutils and GCC link it |
| [binutils](#port-binutils) | The assembler and linker |
| [diffutils](#port-diffutils), [m4](#port-m4), [gawk](#port-gawk) | The GMP and GCC builds run them |
| [gcc](#port-gcc) | The C, C++ and Fortran compiler that every later phase uses |

Six ports come in only as dependencies: [xxhash](#port-xxhash) for binutils, [gmp](#port-gmp),
[mpfr](#port-mpfr) and [mpc](#port-mpc) for GCC and gawk, and [ncurses](#port-ncurses) and
[readline](#port-readline) for gawk. In every other phase the list
[names all the ports it installs](../../kdos/05-developer/build-system.md#every-phase-installs-exactly-its-list).

## The triplet changes

The bootstrap's tools are built for [`x86_64-kdos-linux-musl`]{.idx term="target triplet"}, a name the
build gave them. The ports pass no target, so their configure scripts take the machine's own name, and
everything from here on is built for [`x86_64-pc-linux-musl`]{.idx}. Check it in the chroot with
[`gcc -dumpmachine`]{.idx term="-dumpmachine"}.

Files such as `/usr/bin/gcc` have the same path under both names, so the packages adopt them. Files
with the old name in their path would stay.

## What the gcc hook removes

The [gcc](#port-gcc) package therefore carries an [install hook]{.idx}, a
[`postinstall.sh`](../../kdos/05-developer/writing-ports.md#postinstallsh) that runs each time the
package is installed:

<!-- kfs:include ports/core/toolchain/gcc/postinstall.sh -->

It deletes the bootstrap compiler's private directory, its binutils directory, its C++ headers and every
program in `/usr/bin` with the old name, and GCC's own install manual. Without it a second toolchain would
reach the image.

`PKG_ROOT` is the root that kpkg installs into, and `version` is the recipe's. On a later install there
is nothing left to delete, and the hook does nothing.

## When the phase is over

The compiler and the C library are packages, and no path in the tree has `x86_64-kdos-linux-musl` in
it. Still without an owner are the bootstrap's other command-line tools, which
[Part VI](../06-foundation/intro.md) replaces, the kernel headers, which the `linux` port takes over, and
kpkg and kinstall, which become packages in `41_system`.

## See also

- [The toolchain rebuilt as packages](../../kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost): this phase in the whole build
- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): the steps every port below goes through

<!-- book-nav -->
---

*Part V. Self-hosting.* Previous: [32. Anatomy of a kpkg install](../04-chroot/kpkg-install.md) · [Contents](../README.md) · Next: [Part VI. The build foundation](../06-foundation/intro.md)
