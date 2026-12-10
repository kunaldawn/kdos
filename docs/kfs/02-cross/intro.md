# The cross toolchain

<!-- kfs:phase 00_cross -->
<!-- kfs:order binutils gcc -->

This part builds the cross compiler: a compiler that runs on one system and produces programs for
another. The bootstrap phase uses it to build KDOS's first root, the directory tree that becomes
the system. That root includes the native compiler, which runs on KDOS itself and which every later
port (a package recipe) is built with. Read this part to understand where KDOS's first programs
come from, or before you run or debug the first phase.

A [phase](../../kdos/06-reference/glossary.md#phase) is one stage of the build. The build starts in
the build container, an isolated Alpine Linux environment on your machine. The first phase,
`00_cross`, builds a compiler that runs in that container and produces programs for KDOS. It is two
scripts:

1. binutils, the assembler and linker;
2. a first GCC with only the C and C++ front ends.

The assembler turns the compiler's output into machine code, and the linker joins the pieces into a
program. A front end is the part of GCC that reads one language.

Both scripts install under `build/cross`, beside the root being built rather than inside it, and
nothing they install is shipped. [kpkg](../../kdos/06-reference/glossary.md#kpkg), the KDOS package
manager, does not exist yet, so neither stage is a
[port](../../kdos/06-reference/glossary.md#port). Each is a plain shell script.

The two chapters of this part show the commands of each script as the tree has them and explain
every switch. This page covers three things:

- what the toolchain is for;
- the target name it is built for;
- the environment both scripts run in.

The whole part takes about 8.8 [SBU]{.idx} (standard build units): 1 SBU for binutils, by
definition, and 7.8 for GCC.
[Build times and the SBU](../00-front/conventions.md#build-times-and-the-sbu) explains the unit.

## Why a cross compiler

The container already has a compiler: the previous KDOS release's, in the KDOS SDK, or Alpine's,
in `os-dev`. Either is a [musl](../../kdos/06-reference/glossary.md#musl) compiler for x86-64, the
64-bit PC processor family. That is the same architecture and the same C library that KDOS uses,
and it would turn out working programs.

They would still be the container's programs:

- compiled against the container's headers in `/usr/include`, the files that tell the compiler
  what each library offers;
- linked against the container's libraries in `/usr/lib`;
- configured by scripts that probed the container to decide what the system offers.

Copied into KDOS, each program would carry those assumptions with it.

A [cross toolchain]{.idx} prevents that. It is built for a target that names a system other than
the one it runs on. It is also given `build/fs` as its system root, the directory it treats as the
top of the target system when it looks for headers and libraries. Every header it reads and every
library it links is therefore one this build put there.

Many source packages come with a configure script, which inspects the system and prepares the
build to suit it. Its `--host` option names the system the built programs will run on, and its
`--build` option names the system doing the building. A configure script told
`--host=x86_64-kdos-linux-musl` calls the target's prefixed tools, whose names begin with the
target name: `x86_64-kdos-linux-musl-gcc` and the rest. Whether it also treats the build as a cross
build depends on what else it is told:

- **Given a `--build` that names the container as well**, the two names differ, so it knows it is
  cross-compiling. It does not run the test programs it compiles, which would run in the container
  and report on the container.
- **Given `--host` alone**, it decides by running one such program. The container runs x86-64 musl
  programs, so the program runs and the script concludes it is not cross-compiling.
  [The shape of a step](../03-bootstrap/intro.md#the-shape-of-a-step) in Part III says which steps
  are built this way and what it means for them.

[How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md#the-cross-toolchain-00_cross)
tells the same reasoning as part of the whole build.

## Two target names

A compiler is built for one kind of system, and that system has a name. A target
[triplet]{.idx term="target triplet"} is that name. It has three fields: architecture, vendor and
system. Here they are `x86_64`, `kdos` and `linux-musl`. KDOS uses two triplets.

**`x86_64-kdos-linux-musl`** is the triplet of the build. `script/env/host.env` sets it as
`KDOS_TARGET`. Every compiler that `00_cross` and `10_bootstrap` build is configured for it: the
cross GCC under `build/cross`, and the native GCC that `10_bootstrap` builds into `build/fs`.

Its vendor field, `kdos`, means nothing beyond being different from the container's own triplet.
Because the names differ, a build for this triplet is always a cross build and is never mistaken
for a native one.

**`x86_64-pc-linux-musl`** is the triplet of the compiler KDOS ships. From `20_selfhost` on, the
`gcc` port is configured with no triplet at all. Its configure therefore asks `config.guess`, a
script in the GCC source that works out the triplet of the machine it runs on. It names the machine
`x86_64-pc-linux-musl`. The compiler's files go to `/usr/lib/gcc/x86_64-pc-linux-musl` and the
other paths named after that triplet.

The bootstrap compiler's files carry the other name, so the native compiler overwrites none of
them. The `gcc` port's install hook, a script that runs each time the package is installed, deletes
them once the native compiler is in place (see
[Writing ports](../../kdos/05-developer/writing-ports.md#postinstallsh)).

## The environment

The scripts of a phase read their settings from shell variables. This section goes through those
variables, so that a path or a flag in the next two chapters has a known source.

To source a file is to have the shell read it and keep the variables it sets. Two phases,
`00_cross` and `10_bootstrap`, run in the build container, outside `build/fs`. They are the
container half of the build, and both source the same file through their `phase.env`:

<!-- kfs:include script/env/host.env lines=18-41 pin=2b257ddf3fa1 -->

**`KDOS_TARGET`** is the triplet above.

**`WORKSPACE`** is where the tree is. The container mounts the repository at `/workspace`; `kdos
rebuild` builds from a copy elsewhere and names it in `KDOS_WORKSPACE`. Every path below hangs from
it, so this book writes them relative to the tree: `build/fs` means `/workspace/build/fs` inside the
container.

**`SYSROOT`** is `build/fs`, the root being built. **`CROSS_SYSROOT`** is `build/cross`, where the
cross toolchain is installed. Despite its name, `CROSS_SYSROOT` is not a system root: it is the
toolchain's `--prefix`, the directory it is installed under. The toolchain's system root is
`SYSROOT`.

**`build/tmp`** is emptied every time the file is sourced. Every step sources it, so every
[step](../17-appendices/glossary.md#step) begins with an empty `build/tmp`, which is where it
unpacks its sources.

**`PKG_CONFIG_PATH`, `PKG_CONFIG_LIBDIR` and `PKG_CONFIG_SYSROOT_DIR`** control `pkg-config`, the
tool a build asks for the compiler and linker flags a library needs. A `.pc` file holds the answer
for one library. These three variables make `pkg-config` see only the `.pc` files under `build/fs`
and prefix every path it prints with `build/fs`. A configure that asks for a library finds the one
being built for KDOS, or none, never the container's.

**`PATH`** puts `build/cross/bin` first, so each prefixed tool is found as soon as it is installed.

**`CFLAGS`, `CXXFLAGS` and `LDFLAGS`** are the plain flags of both container phases: `-O2 -pipe`,
with C held to `-std=gnu99`. A standard older than GCC's own default matters wherever GCC builds
its runtime libraries; see
[Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md#a-language-standard-reaching-the-compilers-own-runtime).

Hardening flags are compiler and linker options that make a program harder to attack. Those of the
package phases (see
[the release flags](../../kdos/05-developer/writing-ports.md#the-release-flags)) are not here. kpkg
and kinstall, which no later phase rebuilds, carry them on their own compile lines.

The file ends by sourcing `script/env/common.env`, which every phase shares. Among other
things, that file does the following:

- It appends `-ffile-prefix-map` to the compiler flags and `-Wl,--build-id=sha1` to the link flags.
- It pins `SOURCE_DATE_EPOCH`, `TZ=UTC` and `LC_ALL=C`.
- It sets the job count: `KDOS_JOBS`, or the thread count clamped to one job per 2 GiB of memory,
  exported as `MAKEFLAGS=-jN`.

Because of `MAKEFLAGS`, the plain `make` in every script of this part and the next runs in parallel
without saying so. What those lines are for is in
[Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages).

`00_cross/phase.env` then sets one variable of its own:

<!-- kfs:include script/phases/00_cross/phase.env lines=25-27 pin=9e3304f6f6b7 -->

`MARK` is `build/mark/cross`. Each script ends by touching a file there, which creates it, and
begins by exiting when that file exists. That check is the script's guard: a script that has
finished once is skipped the next time.
[Marks and KDOS_REPLAY](../03-bootstrap/intro.md#marks-and-kdos_replay) in Part III explains the
guard, which every early step shares.

## Running the phase

`make build` runs the phase as part of the whole build. On a tree that has been through it already,
each script stops at its guard at once. To run one script again, name it in a build plan:

```sh
make build BUILD_ARGS="--phases 00_cross --steps 00_cross:00_binutils.sh"
```

This command runs only the `00_cross` phase, and in it only the script `00_binutils.sh`. A step
named in a plan runs with `KDOS_REPLAY=1`, which turns its guard off. See
[Build plans](../../kdos/05-developer/build-system.md#build-plans) for what else a plan changes.

`01_gcc.sh` run again this way rebuilds the compiler and finishes. Its final link is made with
`ln -sfv`, which replaces the `x86_64-kdos-linux-musl-cc` link the first run left.
[The limits.h fix-up](gcc.md#the-limitsh-fix-up) shows the lines.

Each script writes its output to a log of its own: `build/logs/00_cross/0000_binutils.sh.log` and
`build/logs/00_cross/0001_gcc.sh.log`. When a step fails, read the end of its log first.
[Reading a failure](../../kdos/05-developer/build-troubleshooting.md#reading-a-failure) explains
what to look for.

## See also

- [Part III](../03-bootstrap/intro.md): what this compiler builds
- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md#the-cross-toolchain-00_cross): the cross toolchain in the whole journey
- [The build system](../../kdos/05-developer/build-system.md#the-phase-environment): how a phase's environment is assembled

<!-- book-nav -->
---

*Part II. The cross toolchain.* Previous: [5. kdosbuild](../01-preparing/kdosbuild.md) · [Contents](../README.md) · Next: [6. Cross binutils](binutils.md)
