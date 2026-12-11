## About

This is the C++ standard library for bare-metal RISC-V, meaning RISC-V chips that run a program with
no operating system under it. The standard library is the code behind the strings, containers and
streams a C++ program uses. The package holds `libstdc++.a`, `libsupc++.a` and `libstdc++exp.a` for
every multilib of [gcc-riscv64-unknown-elf](#port-gcc-riscv64-unknown-elf), from `rv64gc` with the
`lp64d` ABI down to the `rv32i` variants, and the headers under
`/usr/riscv64-unknown-elf/include/c++`. A multilib is one copy of a library built for one variant of
the processor. Everything is built against [picolibc](#port-picolibc-riscv64-unknown-elf), the C
library for the same target.

With it `riscv64-unknown-elf-g++` can compile and link C++ for RV32 and RV64 microcontrollers and
for the soft cores the FPGA tools synthesise.

It is the second build of the cross compiler's gcc source. libstdc++ compiles against the target C
library, and picolibc is built with that compiler, so the compiler, the C library and this library
are three recipes. It is the same build as [libstdcxx-arm-none-eabi](#port-libstdcxx-arm-none-eabi)
for the other target. How the split works is in
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source).

## Flags

- `--target=riscv64-unknown-elf`, `--prefix=/usr`, `--libexecdir=/usr/lib`,
  `--with-sysroot=/usr/riscv64-unknown-elf`, `--enable-multilib`, `--with-abi=lp64d`,
  `--with-arch=rv64gc` — The options [gcc-riscv64-unknown-elf](#port-gcc-riscv64-unknown-elf) is
  configured with: the default architecture and ABI, and gcc's default RISC-V multilib set beside
  them. They have to match that recipe. The prefix, the sysroot (the directory that holds the
  target's headers and libraries) and the multilib set decide the directories the libraries are
  installed in, and the installed compiler driver searches only its own.
- `--with-native-system-header-dir=/include` — Says where the C library's headers are, relative to
  the sysroot. picolibc's headers are in `/usr/riscv64-unknown-elf/include`, not in the sysroot's
  `/usr/include`. Without the switch the build stops at `fixincludes`, which looks for a directory
  that does not exist.
- `--with-picolibc`, `--without-newlib` — Select libstdc++'s picolibc configuration. That is the
  `os/picolibc` support files and a fixed list of the functions picolibc provides. The list is taken
  without link tests, which a bare-metal target cannot run. `--with-picolibc` also keeps libtool's
  `dlopen` probe, a link test, out of configure. configure tests for newlib before picolibc, so
  `--with-newlib` would take the newlib branch and its `os/newlib` files instead.
- `--with-headers=no` — Does two things in libstdc++'s configure. It takes `#include <stdio.h>` out
  of the prologue autoconf puts in front of every compile test. With `--without-newlib` beside it,
  it also makes the library default to a freestanding build, which `--enable-hosted-libstdcxx`
  reverses.
- `--enable-hosted-libstdcxx` — Builds the hosted library, with streams, strings, containers and the
  rest, rather than the freestanding subset. picolibc can support the hosted one.
- `--disable-libstdcxx-verbose` — Leaves the verbose terminate handler out of the library. That
  handler prints the type and message of an uncaught exception. It also pulls the demangler and
  stdio into every firmware image that can throw.
- `--disable-shared`, `--disable-threads`, `--disable-libstdcxx-pch` — Build static archives only,
  with no thread support and no precompiled headers, as in gcc-riscv64-unknown-elf.
- `--disable-libssp`, `--disable-libgomp`, `--disable-libquadmath`, `--disable-libatomic`,
  `--disable-decimal-float` — Turn off the other target libraries and features a gcc build can make
  for its target. This build installs none of them.
- `--with-zstd=/usr`, `--without-isl` — Set up the host side of the configured compiler as in
  gcc-riscv64-unknown-elf: zstd for compressed LTO streams, and no isl loop optimiser. Nothing of
  the compiler itself is installed from this build.
- `--with-pkgversion="KDOS"` — Sets the string the compiler prints in place of `(GCC)` in its
  version line.
- `CFLAGS_FOR_TARGET`, `CXXFLAGS_FOR_TARGET` — The flags the target libraries are compiled with:
  `-Os -pipe -ffunction-sections -fdata-sections`, and nothing from the host's flags. `-Os`
  optimises for size, because every byte of `libstdc++` a firmware links lands in the part's flash.
  The per-function sections let `--gc-sections` drop what a firmware image does not call. See
  [A language standard reaching the compiler's own runtime](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-language-standard-reaching-the-compilers-own-runtime).

## Patches

- `picolibc-long-double-math.patch` — In both `libstdc++-v3/configure.ac` and the generated `configure`, adds the `HAVE_*L` definitions (`HAVE_ACOSL` through `HAVE_TANHL`) for the `long double` maths functions to libstdc++'s picolibc branch. That branch defines only the `float` ones, although picolibc has both. Without the definitions `<cmath>` declares no `std::acosl` and its kin, and the C++23 `std` module does not compile.

## Notes

- **The build log is checked for the `std` module.** When the module interface fails, make prints
  `stamp-modules-bits] Error 1 (ignored)` and goes on. The package would then ship a
  `libstdc++.modules.json` that advertises a module that does not exist. To catch this, `build.sh`
  tees the output of `make all-target-libstdc++-v3` to a log, fails on make's own exit status, and
  fails again if that line is in the log.
- **Only libstdc++ is installed.** The install runs `make install` in
  `riscv64-unknown-elf/libstdc++-v3`. It does not use the top-level `install-target-libstdc++-v3`,
  which installs `libgcc` first and would give this package files gcc-riscv64-unknown-elf owns.
  Three more things are deleted: the libtool `.la` files, the `-gdb.py` pretty-printer loaders
  beside each archive, and `/usr/share`. The printers would land there in
  `/usr/share/gcc-<version>/python`, the host [gcc](#port-gcc)'s own path, and a loader beside a
  static archive is never auto-loaded anyway.
- **The version is the compiler's.** The recipe carries the gcc tarball under
  gcc-riscv64-unknown-elf's file name and checksum, and both recipes carry `group =
  gcc-riscv64-unknown-elf`, so the two are bumped together.
