## About

This is GCC as a cross compiler for bare-metal ARM: it runs on this machine and produces code for
ARM chips that run a program with no operating system under it. It installs the `arm-none-eabi-gcc`
and `arm-none-eabi-g++` drivers, the compilers behind them, and `libgcc`, the compiler's own
run-time routines, for every multilib of the `rmprofile` set. A multilib is one copy of a library
built for one variant of the processor; `rmprofile` covers the Cortex-M and Cortex-R parts.

It is the first of three recipes built from one gcc source. This one is built before any C library
exists for the target. [picolibc](#port-picolibc-arm-none-eabi) is then compiled with it, and
[libstdcxx-arm-none-eabi](#port-libstdcxx-arm-none-eabi) builds the same source again against
picolibc. The assembler and linker it drives come from
[binutils-arm-none-eabi](#port-binutils-arm-none-eabi).

## Flags

- `--target=arm-none-eabi` — Makes the compiler produce code for bare-metal ARM rather than for
  this machine. Every installed program carries the `arm-none-eabi-` prefix.
- `--with-sysroot=/usr/arm-none-eabi` — The directory the compiler searches for the target's
  headers and libraries, where picolibc installs them.
- `--without-headers`, `--with-newlib` — Build the compiler and `libgcc` with no C library for the
  target. `libgcc` is then compiled without the target's headers, and configure takes no link
  tests, which a bare-metal target cannot run.
- `--with-multilib-list=rmprofile` — Builds `libgcc` for each Cortex-M and Cortex-R variant of
  the `rmprofile` set.
- `--with-zstd=/usr`, `--without-isl` — zstd for compressed LTO streams, and no isl loop
  optimiser, which has no port.
- `CFLAGS_FOR_TARGET` — `-Os -pipe -ffunction-sections -fdata-sections`, and nothing from the
  host's flags. See
  [A language standard reaching the compiler's own runtime](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-language-standard-reaching-the-compilers-own-runtime).

## Notes

- **The target `libgcc` carries debug information.** libgcc's makefile adds its own `-g` after
  every flag it is given, and GCC's top-level makefile passes no variable from its command line
  down to it, so no flag in this recipe removes it. The DWARF stays in the firmware's ELF file;
  `objcopy -O binary` and `-O ihex`, which make the image written to the part's flash, copy only
  the sections the part loads. `testing/debuginfo.py` leaves the target's directories out.
- **The host programs carry none of their own.** They are compiled with the tree's flags. What
  DWARF they can carry is from the pieces of the host [gcc](#port-gcc)'s `libgcc.a` they link,
  which that port strips.
- **Only the compiler and `libgcc` are installed** (`install-gcc install-target-libgcc`), and the
  info manuals and the `gfdl`, `fsf-funding` and `gpl` pages under `man7` are removed: the host
  gcc installs the same names.
