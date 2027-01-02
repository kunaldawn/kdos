# The cross toolchain

<!-- kfs:phase 00_cross -->
<!-- kfs:order binutils gcc -->

The first [phase](../17-appendices/glossary.md#phase) of the build, `00_cross`, makes a compiler
that runs in the build container and produces programs for KDOS. It has two scripts: one builds
binutils, the assembler and linker, and the other a first GCC for C and C++. The next part uses them
to build the first KDOS root.

Both install under `build/cross`, outside the root being built, and nothing in that directory is
shipped. [kpkg](../17-appendices/glossary.md#kpkg) does not exist yet, so these steps are plain shell
scripts and not ports. Together they take about 8.8 [SBU](../17-appendices/glossary.md#sbu).

## Why a cross compiler

The container already has a compiler for the same processor and the same C library. Its programs,
though, would be built against the container's headers and libraries, and configured by scripts that
looked at the container.

A [cross toolchain]{.idx} has a target name of its own and takes `build/fs` as its system root. Every
header it reads and every library it links is one this build put there. A configure script given
`--host=x86_64-kdos-linux-musl` uses its tools, whose names all start with that name.

## Two target names

A target [triplet]{.idx term="target triplet"} names a kind of system: processor, vendor and system.
KDOS uses two.

`x86_64-kdos-linux-musl`
: The name the build uses, set as `KDOS_TARGET` in `script/env/host.env`. The cross tools and the
  bootstrap's native compiler have it. Its vendor field, `kdos`, only makes the name differ from
  the container's own, so that the build counts as a cross build.

`x86_64-pc-linux-musl`
: The name of the compiler KDOS ships. From `20_selfhost` on, the `gcc` port is configured with no
  triplet, and GCC's `config.guess` picks this one. Its files go under
  `/usr/lib/gcc/x86_64-pc-linux-musl`, so they do not overwrite the bootstrap's. The port's
  [install hook](../05-selfhost/intro.md#what-the-gcc-hook-removes) deletes those.

## The environment

Both phases that run outside the new root, `00_cross` and `10_bootstrap`, load the same settings
through their `phase.env`:

<!-- kfs:include script/env/host.env lines=18-41 pin=2b257ddf3fa1 -->

- `SYSROOT` is `build/fs`, the root being built. `CROSS_SYSROOT` is `build/cross`, which is where the
  toolchain is installed and not a system root.
- `build/tmp` is emptied each time the file is loaded, so every step starts with a clean place to
  unpack its sources.
- The `PKG_CONFIG_*` variables let `pkg-config` see only the libraries under `build/fs`.
- `PATH` starts with `build/cross/bin`, so a tool is found as soon as it is installed.
- `CFLAGS` is plain `-O2 -pipe -std=gnu99`. The
  [release flags](../../kdos/05-developer/writing-ports.md#the-release-flags) start with the
  package phases. kpkg and kinstall carry hardening flags on their own compile lines.

Paths in this book are relative to the repository, which the container mounts at `/workspace`.
`kdos rebuild` works on a copy elsewhere and names it in `KDOS_WORKSPACE`.

The last line loads `script/env/common.env`, which every phase shares. It sets the job count and the
settings that make builds [reproducible](../../kdos/03-architecture/packaging.md#reproducible-packages).
`MAKEFLAGS` carries the job count, so a plain `make` already runs in parallel. The count is
`KDOS_JOBS`, or else the number of threads, limited to one job for each 2 GiB of memory.

`00_cross/phase.env` adds one variable, the directory for this phase's marks:

<!-- kfs:include script/phases/00_cross/phase.env lines=25-27 pin=9e3304f6f6b7 -->

A script leaves a file there when it finishes, and skips its work when it finds that file (see
[Marks and KDOS_REPLAY](../03-bootstrap/intro.md#marks-and-kdos_replay)).

## Running the phase

`make build` runs the phase as part of the whole build. To run one script again, name it:

```sh
make build BUILD_ARGS="--phases 00_cross --steps 00_cross:00_binutils.sh"
```

Each script has its own log, `build/logs/00_cross/0000_binutils.sh.log` and
`build/logs/00_cross/0001_gcc.sh.log`. When a step fails, read the end of its log first (see
[Reading a failure](../../kdos/05-developer/build-troubleshooting.md#reading-a-failure)).

## See also

- [Part III](../03-bootstrap/intro.md): what this compiler builds
- [Build plans](../../kdos/05-developer/build-system.md#build-plans): naming steps to run again

<!-- book-nav -->
---

*Part II. The cross toolchain.* Previous: [5. kdosbuild](../01-preparing/kdosbuild.md) · [Contents](../README.md) · Next: [6. Cross binutils](binutils.md)
