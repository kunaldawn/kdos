# Cross binutils

GNU binutils is a set of programs that a compiler works with. It holds the assembler, the
linker, and the tools that read and rewrite object files. An object file is the compiled machine
code of one source file, before it is linked into a program.

The first step of the build compiles binutils so that it runs in the build container and writes
code for `x86_64-kdos-linux-musl`. That name is the triplet of the build: the name a toolchain
uses for the kind of system it produces programs for ([Part II](intro.md) explains it). A set of
tools that runs on one system and writes code for another is a
[cross toolchain](../17-appendices/glossary.md#cross-toolchain). This step matters for two
reasons:

- The cross GCC needs it before it can be built.
- It is the unit of build time this book measures in (see
  [Build times and the SBU](../00-front/conventions.md#build-times-and-the-sbu)).

This page shows the commands of `script/phases/00_cross/00_binutils.sh`, explains each configure
switch, lists what it installs, and compares it with the two later builds of the same source.

**Source:** the archive of the [binutils](#port-binutils) port\
**Installs into:** `build/cross`\
**Approximate build time:** 1 SBU, by definition; 43 seconds on the machine that measured this
book's build times

## Installation of cross binutils

These are the commands the step runs. They unpack the source, configure it, compile it and
install it:

<!-- kfs:include script/phases/00_cross/00_binutils.sh lines=24-39 pin=514c2d0cae2a -->

`extract_port_source` unpacks the port's archive into `build/tmp` and prints the directory it made.
[Part III](../03-bootstrap/intro.md#how-a-step-finds-its-source) describes it.

binutils is built in a `build` directory of its own, as its documentation asks. That keeps the
source tree clean.

### The meaning of the configure options

`configure` is the script in the source that prepares the build. Each switch below tells it one
thing about what to build or where to install it.

`--target=$KDOS_TARGET`
: Build tools that run here and write for `x86_64-kdos-linux-musl`. Every program is installed
  with that name in front, as `build/cross/bin/x86_64-kdos-linux-musl-ld` and the like. These are
  the names a configure script given `--host` looks for. Ten of the programs, `as`, `ld` and `ar`
  among them, are installed a second time under their plain names in
  `build/cross/x86_64-kdos-linux-musl/bin`. That is where the cross GCC looks for its assembler
  and linker.

`--with-sysroot=$SYSROOT`
: Make `build/fs` the linker's root. The linker looks up its default library directories,
  `/usr/lib` among them, under `build/fs`. It does the same for every absolute path in a linker
  script, a text file that tells the linker which files to read and how to lay out its output.
  So `-lc` finds `build/fs/usr/lib/libc.so` and never the container's.

`--prefix=$CROSS_SYSROOT`
: Install under `build/cross`.

`--disable-nls`
: Build no message catalogues, the files that hold a program's messages in other languages. A
  build log is read in English, and nothing in this toolchain outlives the bootstrap.

`--disable-werror`
: Keep the warnings that the container's compiler raises in binutils' sources as warnings, so a
  newer warning does not stop the build.

`--disable-multilib`
: KDOS has one ABI, 64-bit x86. An ABI, or application binary interface, is the set of
  conventions that compiled code follows when it calls other compiled code. The switch belongs
  to the top-level configure that binutils shares with GCC, where it governs the libraries built
  for the target. binutils builds none, so the switch changes nothing here. It keeps this line
  saying what the GCC line beside it says.

`--enable-new-dtags`
: Make the linker write a `-rpath` as `DT_RUNPATH` rather than the older `DT_RPATH`. A run path
  is a list of directories, recorded in a program, where its shared libraries are looked for
  when it starts. The dynamic linker is the program that loads those libraries. It searches
  `DT_RUNPATH` after `LD_LIBRARY_PATH`, so a run path never overrides the environment.

`--enable-gprofng=no`
: Do not build gprofng, the newer profiler. binutils' configure already leaves it out for every
  `*-musl*` target, so this switch states the result and does not change it.

`--enable-default-hash-style=gnu`
: Write only the GNU symbol hash table, `.gnu.hash`, into shared objects and dynamic executables.
  A shared object is the file a shared library is stored in, and a dynamic executable is a
  program that loads shared libraries when it starts. A symbol hash table is the index the
  dynamic linker uses to find a function or variable by name. On a Linux target the linker
  otherwise writes the classic SysV `.hash` as well. musl's dynamic linker reads `.gnu.hash` when
  it is present, so the second table is never used.

`make` compiles the programs and `make install` copies them into place. Neither takes any
options. The job count comes from `MAKEFLAGS`, which `common.env` sets (see
[Part II](intro.md#the-environment)).

## Contents of cross binutils

**Installed programs**, in `build/cross/bin`, each prefixed `x86_64-kdos-linux-musl-`:
[`addr2line`]{.idx}, [`ar`]{.idx}, [`as`]{.idx}, [`c++filt`]{.idx}, [`elfedit`]{.idx},
[`gprof`]{.idx}, [`ld`]{.idx}, [`ld.bfd`]{.idx}, [`nm`]{.idx}, [`objcopy`]{.idx},
[`objdump`]{.idx}, [`ranlib`]{.idx}, [`readelf`]{.idx}, [`size`]{.idx}, [`strings`]{.idx} and
[`strip`]{.idx}.

**Installed directory:** `build/cross/x86_64-kdos-linux-musl`. It holds:

- unprefixed copies of `ar`, `as`, `ld`, `ld.bfd`, `nm`, `objcopy`, `objdump`, `ranlib`,
  `readelf` and `strip` in `bin`;
- the linker scripts in `lib/ldscripts`.

`build/cross/lib/bfd-plugins` holds `libdep.so`, the linker plugin that links the libraries an
archive records in its `__.LIBDEP` member.

What each program does:

`as`
: The assembler: turns the assembly GCC writes into object files.

`ld`, `ld.bfd`
: The linker, under its generic name and its implementation's name. It joins object files and
  libraries into an executable or a shared object.

`ar`, `ranlib`
: Make static archives and index them. A static archive is one file that packs several object
  files into a library.

`nm`, `objdump`, `readelf`, `size`, `strings`, `addr2line`, `c++filt`
: Read object files: symbols, sections, headers, sizes, printable strings, the source line of an
  address, and demangled C++ names.

`objcopy`, `strip`, `elfedit`
: Rewrite object files: copy and convert sections, remove symbols, change ELF header fields. ELF
  is the file format of object files, libraries and programs on Linux.

`gprof`
: The call-graph profiler.

## Built again later

The same source is built twice more, and each build replaces this one in its own place.

### Native binutils

[Native binutils](../03-bootstrap/090-binutils.md), in `10_bootstrap`, is compiled by the cross GCC
to run on KDOS. It keeps every switch above except the three that make a [cross toolchain]{.idx}:

- `--target` and `--with-sysroot` go;
- `--prefix` becomes `/usr`;
- `--host=$KDOS_TARGET` comes in.

It installs into `build/fs/usr` through `DESTDIR`, the variable that makes `make install` copy
the files under another directory.

### The binutils port

The [binutils](#port-binutils) port, in `20_selfhost`, is the one KDOS ships. It is built inside
the [chroot](../17-appendices/glossary.md#chroot) with no triplet, and it adds what a system's
binutils needs:

- shared `libbfd` and `libopcodes` (`--enable-shared`);
- the linker plugin interface and LTO support (`--enable-plugins`, `--enable-lto`); LTO is
  link-time optimisation, in which the compiler optimises the whole program when it is linked;
- deterministic archives (`--enable-deterministic-archives`);
- 64-bit BFD on every host (`--enable-64-bit-bfd`);
- the system zlib and xxHash (`--with-system-zlib`, `--with-xxhash`).

It leaves out `--disable-multilib`, `--enable-new-dtags`, `--enable-gprofng=no` and
`--enable-default-hash-style=gnu`.

The last of these has a visible effect. A program linked by the shipped linker carries both `.hash`
and `.gnu.hash`. A program linked by the bootstrap toolchain carries only `.gnu.hash`. You can see
this in a built root:

- `build/fs/usr/bin/ls`, built by a port, has both tables.
- `build/fs/usr/bin/kpkg`, which is always compiled by the cross toolchain, has only the GNU one.

`readelf -S` lists a file's sections and shows which tables it has.

## See also

- [Part II](intro.md): the cross toolchain and its environment
- [Cross GCC, pass 1](gcc.md): the compiler that drives these tools
- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md#the-cross-toolchain-00_cross): where this step sits in the whole build

<!-- book-nav -->
---

*Part II. The cross toolchain, chapter 6.* Previous: [Part II. The cross toolchain](intro.md) · [Contents](../README.md) · Next: [7. Cross GCC, pass 1](gcc.md)
