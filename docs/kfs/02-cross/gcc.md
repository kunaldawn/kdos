# Cross GCC, pass 1

This step builds a compiler that runs in the container and writes programs for
`x86_64-kdos-linux-musl`. There is no C library for that target yet, so the compiler is built without
C library headers, shared libraries, threads or the C++ standard library. That is enough to compile
[musl]{.idx}, and with musl in place it compiles the rest of the bootstrap.

**Source:** the [gcc](#port-gcc), [gmp](#port-gmp), [mpfr](#port-mpfr) and [mpc](#port-mpc) ports\
**Installs into:** `build/cross`\
**Approximate build time:** 7.8 SBU

## Installation of cross GCC

GCC needs the GMP, MPFR and MPC libraries. Unpack all four sources, and link the three libraries into
the GCC tree under the names its build looks for:

<!-- kfs:include script/phases/00_cross/01_gcc.sh lines=24-34 pin=6d3ecb33bc32 -->

GCC then builds them as part of itself and links them statically, so the cross compiler needs none of
the container's copies.

Configure, compile and install from a separate directory:

<!-- kfs:include script/phases/00_cross/01_gcc.sh lines=36-61 pin=3f43c2b33782 -->

### The meaning of the configure options

`--target`, `--with-sysroot`, `--prefix`, `--disable-nls`, `--disable-multilib`
: The same as for [binutils](binutils.md#the-meaning-of-the-configure-options). The compiler reads
  headers and libraries from `build/fs` only.

`--without-headers`, `--with-newlib`
: Build `libgcc` without the parts that need a C library. Nothing of newlib is used; the switch is
  GCC's way to say that no C library is available.

`--enable-languages=c,c++`
: Build the C and C++ compilers only.

`--enable-default-pie`, `--enable-default-ssp`
: Make position-independent programs with stack protection by default, as the shipped compiler does.

`--enable-initfini-array`
: Use `.init_array` and `.fini_array` for code that runs before and after `main`. A cross build
  cannot test for this, so the switch states it.

`--disable-shared`
: Build `libgcc` as a static library only. A shared one would need a C library.

`--disable-threads`, `--disable-libatomic`, `--disable-libgomp`, `--disable-libquadmath`, `--disable-libssp`, `--disable-libvtv`, `--disable-libstdcxx`
: Leave out the parts that need a C library. [Step 030](../03-bootstrap/030-libstdcxx.md) builds
  libstdc++ once musl exists.

`--disable-bootstrap`
: Build the compiler once. GCC's three-stage build needs a compiler for the machine it runs on.

`BUILD_INFO=no-info`
: Do not regenerate the manuals with `makeinfo`.

## The limits.h fix-up

GCC found no system `limits.h` while it built, so it installed one that never includes the system's.
Programs would then miss `PATH_MAX` and the other limits that musl defines. Write the full header
the way GCC's own build does, and give the compiler its second name:

<!-- kfs:include script/phases/00_cross/01_gcc.sh lines=63-67 pin=eab764b57545 -->

The header goes into the `include` directory beside `libgcc.a`, and includes musl's `limits.h` from
step 020 on. The link lets a
configure script that looks for `x86_64-kdos-linux-musl-cc` find this compiler.

## Contents of cross GCC

**Installed programs**, in `build/cross/bin`, each with `x86_64-kdos-linux-musl-` in front:
[`c++`]{.idx}, [`cc`]{.idx} (the link), [`cpp`]{.idx}, [`g++`]{.idx}, [`gcc`]{.idx},
[`gcc-ar`]{.idx}, [`gcc-nm`]{.idx}, [`gcc-ranlib`]{.idx}, [`gcov`]{.idx}, [`gcov-dump`]{.idx},
[`gcov-tool`]{.idx} and [`lto-dump`]{.idx}

**Installed libraries:** [`libgcc.a`]{.idx} and [`libgcov.a`]{.idx}, with the start and end files
`crtbegin*.o` and `crtend*.o`, in `build/cross/lib/gcc/x86_64-kdos-linux-musl/<version>`

**Internal programs:** [`cc1`]{.idx}, [`cc1plus`]{.idx}, [`collect2`]{.idx}, [`lto1`]{.idx} and
[`lto-wrapper`]{.idx}, in `build/cross/libexec/gcc/x86_64-kdos-linux-musl/<version>`

The [gcc](#port-gcc) port's page describes the programs.

## Built again later

[Native GCC](../03-bootstrap/100-gcc.md), at the end of the bootstrap, is compiled by this compiler
and runs on KDOS. It has the shared libraries, threads and libstdc++ that this one lacks.

The [gcc](#port-gcc) port, in `20_selfhost`, is the compiler KDOS ships and the one every later port
is built with. It adds Fortran and LTO, hardens its own programs, and takes the name
`x86_64-pc-linux-musl` (see [Two target names](intro.md#two-target-names)).

## See also

- [musl libc](../03-bootstrap/020-musl-libc.md): the first program this compiler builds
- [Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md#a-language-standard-reaching-the-compilers-own-runtime): a `-std=` flag and GCC's runtime libraries

<!-- book-nav -->
---

*Part II. The cross toolchain, chapter 7.* Previous: [6. Cross binutils](binutils.md) · [Contents](../README.md) · Next: [Part III. The bootstrap](../03-bootstrap/intro.md)
