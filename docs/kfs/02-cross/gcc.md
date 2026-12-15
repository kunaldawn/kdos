# Cross GCC, pass 1

GCC is the compiler: the program that turns C and C++ source code into programs a machine can
run. This second step of the [cross toolchain](../17-appendices/glossary.md#cross-toolchain)
compiles a GCC that runs in the build container and writes programs for
`x86_64-kdos-linux-musl`. That is the name of the kind of system this build targets, explained in
[Two target names](intro.md#two-target-names).

It is a deliberately incomplete compiler. A C library is the library that gives C programs their
basic functions, such as opening a file or allocating memory, and there is no C library for the
target yet. So this GCC is built with no libc headers, no shared libraries, no threads and no C++
standard library. That is enough to compile [musl]{.idx}, the C library of KDOS. With musl in
place, it is enough to compile everything else `10_bootstrap` builds.

This page covers four things:

- the commands of `script/phases/00_cross/01_gcc.sh`;
- what each switch means;
- the `limits.h` fix-up that follows the install;
- what the compiler leaves in `build/cross`.

**Source:** the archives of the [gcc](#port-gcc), [gmp](#port-gmp), [mpfr](#port-mpfr) and
[mpc](#port-mpc) ports\
**Installs into:** `build/cross`\
**Approximate build time:** 7.8 SBU

An [SBU](../17-appendices/glossary.md#sbu) is the unit this book gives build times in.

## Installation of cross GCC

GCC needs three mathematical libraries, GMP, MPFR and MPC, to fold constants at compile time.
Folding a constant means working out the value of an expression made only of fixed numbers while
compiling, so the finished program does not have to. The step unpacks all four sources and links
the three libraries into the GCC tree under the names GCC's build looks for:

<!-- kfs:include script/phases/00_cross/01_gcc.sh lines=24-34 pin=6d3ecb33bc32 -->

With a `gmp`, `mpfr` and `mpc` directory at the top of its source, GCC builds the three as part of
itself and links them statically into its compiler proper, the programs that do the compiling
itself. Linking statically copies a library's code into the program that uses it. The cross
compiler therefore depends on none of the container's libraries for them.

Configure and build in a separate directory. `configure` prepares the build according to the
switches it is given, `make all` compiles, and `make install` copies the result into place:

<!-- kfs:include script/phases/00_cross/01_gcc.sh lines=36-61 pin=3f43c2b33782 -->

### The meaning of the configure options

`--target=$KDOS_TARGET`, `--with-sysroot=$SYSROOT`, `--prefix=$CROSS_SYSROOT`
: These three mean the same as they do for
  [binutils](binutils.md#the-meaning-of-the-configure-options). The result is a compiler for
  `x86_64-kdos-linux-musl`, whose system root is `build/fs` and which is installed under
  `build/cross`. The system root is the directory the compiler treats as the top of the target
  system. With the system root set, the compiler searches `build/fs/usr/include` and
  `build/fs/usr/lib` and never the container's directories.

`--without-headers`, `--with-newlib`
: Build with no C library headers. `libgcc` is GCC's library of support routines, which it links
  into the programs it compiles. Together the two switches define `inhibit_libc` while `libgcc` is
  compiled, so the parts of it that need a C library are left out. Nothing of newlib is used:
  `--with-newlib` is the conventional way to say that the target's C library is not available.

`--enable-languages=c,c++`
: Build the C and C++ front ends. A front end is the part of GCC that reads one language. C is
  what musl is written in. The C++ front end compiles
  [libstdc++](../03-bootstrap/030-libstdcxx.md) once musl exists, and after it every C++ program of
  the bootstrap, GCC's own native build among them.

`--enable-default-pie`, `--enable-default-ssp`
: Compile position-independent executables and use the stack protector unless told otherwise. A
  position-independent executable is a program that can be loaded at any address in memory. The
  stack protector is a check the compiler adds to functions, which stops the program when a
  function's stack memory has been overwritten. Every program of the bootstrap is compiled with
  this compiler, so every one of them is hardened the way the packages that replace them are.
  musl provides the stack protector's failure handler, so no separate `libssp` is needed.

`--enable-initfini-array`
: Run constructors and destructors through `.init_array` and `.fini_array`. Constructors and
  destructors here are functions that run before a program's `main` starts and after it ends. A
  cross build cannot test the target for this. GCC's `config.gcc` presumes it for every Linux
  target except uClibc, so on this [triplet]{.idx term="target triplet"} the switch states the
  default.

`--disable-nls`
: Build no message catalogues. A message catalogue holds a program's messages translated into
  another language.

`--disable-shared`
: Build `libgcc` as a static archive only. A static archive is a file of compiled code that is
  copied into each program linked with it. A shared library is loaded when the program runs
  instead. A shared `libgcc_s` would have to be linked against a C library.

`--disable-multilib`
: Build for 64-bit x86 alone. KDOS has no 32-bit C library to pair a 32-bit `libgcc` with.

`--disable-threads`
: There is no thread library to build against, so `libgcc` is built for a single thread.

`--disable-libatomic`, `--disable-libgomp`, `--disable-libquadmath`, `--disable-libssp`, `--disable-libvtv`
: Leave out the runtime libraries that need a C library to build. None of them is wanted from a
  compiler whose only task is the bootstrap.

`--disable-libstdcxx`
: Leave out the C++ standard library. It needs a C library, and
  [step 030](../03-bootstrap/030-libstdcxx.md) builds it from the same source once musl is in
  `build/fs`.

`--disable-bootstrap`
: Build the compiler once, with the container's compiler. The alternative is GCC's three-stage
  build, in which GCC compiles itself and compares the results. That build needs a compiler that
  writes programs for the machine it runs on, and this one writes them for
  `x86_64-kdos-linux-musl`. GCC's configure therefore already leaves bootstrapping off when the
  host and target differ, and the switch states it.

`BUILD_INFO=no-info`
: Given to both `make` lines. It tells the build to run no `makeinfo`, so no manual is regenerated
  from its Texinfo source. The release archive ships GCC's manuals already built, and
  `make install` still copies those into `build/cross/share/info`.

## The limits.h fix-up

After the install, the step repairs one header file and gives the compiler a second name:

<!-- kfs:include script/phases/00_cross/01_gcc.sh lines=63-67 pin=eab764b57545 -->

`limits.h` is the header that tells a C program the limits of the system, such as the longest
path a file may have. Two headers of that name work together. GCC installs a `limits.h` of its
own in its private include directory. Normally that header ends by including the system's
`limits.h` with `#include_next`.

GCC decides which version to install by looking for the system header while it builds. Here it
found none, because musl's headers are not in `build/fs` yet. So it installed a self-contained
header that never includes the system's. Every program compiled afterwards would then miss what
musl's `limits.h` defines, such as `PATH_MAX`.

The `cat` writes the full header the way GCC's build does when the system header exists. It joins
three files: the `limitx.h` prologue, GCC's own `glimits.h`, and the `limity.h` epilogue. The
result goes into the include directory beside `libgcc.a`, which `-print-libgcc-file-name`
locates. The `#include_next` finds musl's `limits.h` from step 020 onwards.

The link then gives the compiler the name `x86_64-kdos-linux-musl-cc`. A configure script given
`--host` looks for the target's `gcc` first and its `cc` after it; with the link, either name finds
this compiler. `-f` replaces a link already in `build/cross`, so the step can be run again over
it.

## Contents of cross GCC

This section lists what the step installs, and then says what each piece does. Several entries
mention LTO. That is link-time optimisation, in which the compiler optimises the whole program
when it is linked instead of one source file at a time.

**Installed programs**, in `build/cross/bin`, each prefixed `x86_64-kdos-linux-musl-`: [`c++`]{.idx},
[`cc`]{.idx} (the link), [`cpp`]{.idx}, [`g++`]{.idx}, [`gcc`]{.idx}, `gcc-` followed by the version, [`gcc-ar`]{.idx}, [`gcc-nm`]{.idx},
[`gcc-ranlib`]{.idx}, [`gcov`]{.idx}, [`gcov-dump`]{.idx}, [`gcov-tool`]{.idx} and [`lto-dump`]{.idx}.

**Installed libraries**, in `build/cross/lib/gcc/x86_64-kdos-linux-musl/<version>`: [`libgcc.a`]{.idx},
[`libgcov.a`]{.idx}, and the start and end files `crtbegin*.o`, `crtend*.o`, [`crtfastmath.o`]{.idx} and
`crtprec*.o`. `build/cross/lib` holds [`libcc1`]{.idx}, the library through which GDB's `compile`
command drives GCC.

**Installed directories:** the compiler proper ([`cc1`]{.idx}, [`cc1plus`]{.idx}, [`collect2`]{.idx}, [`lto1`]{.idx},
[`lto-wrapper`]{.idx}, the LTO plugin and `g++-mapper-server`, the C++ modules mapper) in `build/cross/libexec/gcc/x86_64-kdos-linux-musl/<version>`,
and GCC's private headers, [`limits.h`]{.idx} among them, in the `include` directory beside `libgcc.a`.
Step 030 adds the C++ headers in `build/cross/x86_64-kdos-linux-musl/include/c++/<version>`.

`gcc`, `cc`
: The C compiler driver. It runs the preprocessor, the compiler proper, the assembler and the
  linker in turn.

`g++`, `c++`
: The C++ compiler driver.

`cpp`
: The C preprocessor, which handles the `#include` and `#define` lines of a source file before
  it is compiled.

`gcc-ar`, `gcc-nm`, `gcc-ranlib`
: Wrappers that hand [`ar`]{.idx}, [`nm`]{.idx} and [`ranlib`]{.idx} the LTO plugin, so archives of LTO objects get a
  symbol index.

`gcov`, `gcov-dump`, `gcov-tool`
: The coverage tools. Coverage is a record of which lines of a program ran during a test.

`lto-dump`
: Prints the contents of LTO object files.

`libgcc.a`
: The routines the compiler calls for operations the processor has no instruction for, and the
  unwinder. The unwinder is the code that walks back through the functions in progress, which
  C++ exceptions rely on.

## Built again later

GCC is built again after this step: at the end of the bootstrap, and as the port KDOS ships.

[Native GCC](../03-bootstrap/100-gcc.md), at the end of `10_bootstrap`, is compiled by this
compiler to run on KDOS. Compared with this step:

- It is still configured for `x86_64-kdos-linux-musl`.
- With musl in `build/fs`, it builds what this one leaves out for want of a C library: shared
  libraries, POSIX threads and libstdc++.
- It still passes `--disable-libatomic`, `--disable-libgomp`, `--disable-libquadmath`,
  `--disable-libssp` and `--disable-libvtv`, and adds `--disable-libsanitizer`.
- It applies the `gcc` port's `t-linux64-lib.patch`.
- It installs with the port's own paths (`--libexecdir=/usr/lib`).

The [gcc](#port-gcc) port, in `20_selfhost`, is the compiler KDOS ships. It is built inside the
[chroot](../17-appendices/glossary.md#chroot) with no triplet, so it becomes
`x86_64-pc-linux-musl` (see [Two target names](intro.md#two-target-names)). Its configuration:

- It adds the Fortran and LTO front ends (`--enable-languages=c,c++,fortran,lto`).
- It adds POSIX threads.
- Its compiler binary is hardened (`--enable-host-pie`, `--enable-host-bind-now`).
- It puts build IDs on everything it links (`--enable-linker-build-id`). A build ID is an
  identifier the linker stores in a file it writes.
- It uses the system zlib.
- Its target libraries are built with `CFLAGS_FOR_TARGET`, with `-std=` cut out.
- It removes the debugging information from every program, library and archive it installs
  (`strip --strip-debug`). `libgcc` compiles with its own `-g` whatever flags it is given, and
  without the strip every program that links a piece of `libgcc.a` would carry it.
- It identifies itself as `KDOS` (`--with-pkgversion`).
- It passes none of the `--disable-lib*` switches.

It is the compiler every port from that point on is built with.

## See also

- [Part II](intro.md): the [cross toolchain]{.idx} and its environment
- [Cross binutils](binutils.md): the assembler and linker this compiler drives
- [musl libc](../03-bootstrap/020-musl-libc.md): the first thing this compiler builds
- [Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md#a-language-standard-reaching-the-compilers-own-runtime): the `-std=` flag and GCC's runtime libraries

<!-- book-nav -->
---

*Part II. The cross toolchain, chapter 7.* Previous: [6. Cross binutils](binutils.md) · [Contents](../README.md) · Next: [Part III. The bootstrap](../03-bootstrap/intro.md)
