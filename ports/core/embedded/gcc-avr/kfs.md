## About

This is GCC as a cross compiler for Microchip's 8-bit AVR microcontrollers, the chips of the classic
Arduino boards: it runs on this machine and produces code for an AVR. It installs the `avr-gcc` and
`avr-g++` drivers, the compilers behind them, and `libgcc`, the compiler's own run-time routines,
for every AVR core family.

It is built before any C library exists for AVR. [avr-libc](#port-avr-libc) is then compiled with
it. The assembler and linker it drives come from [binutils-avr](#port-binutils-avr).

## Flags

- `--target=avr` — Makes the compiler produce code for AVR rather than for this machine. Every
  installed program carries the `avr-` prefix.
- `--with-sysroot=/usr/avr` — The directory the compiler searches for the target's headers and
  libraries, where avr-libc installs them.
- `--without-headers`, `--with-newlib` — Build the compiler and `libgcc` with no C library for the
  target. `libgcc` is then compiled without the target's headers, and configure takes no link
  tests, which a bare-metal target cannot run.
- `--enable-multilib` — Builds `libgcc` once for each AVR core family, from the small ATtiny cores
  to the ATmega and ATxmega ones.
- `--with-zstd=/usr`, `--without-isl` — zstd for compressed LTO streams, and no isl loop
  optimiser, which has no port.
- `CFLAGS_FOR_TARGET` — `-Os -pipe -ffunction-sections -fdata-sections`, and nothing from the
  host's flags. See
  [A language standard reaching the compiler's own runtime](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-language-standard-reaching-the-compilers-own-runtime).

## Notes

- **The target `libgcc` carries debug information.** libgcc's makefile adds its own `-g` after
  every flag it is given, and GCC's top-level makefile passes no variable from its command line
  down to it, so no flag in this recipe removes it. The DWARF stays in the firmware's ELF file;
  `objcopy -O ihex`, which makes the image written to the part's flash, copies only the sections
  the part loads. `testing/debuginfo.py` leaves the target's directories out.
- **The host programs carry none of their own.** They are compiled with the tree's flags. What
  DWARF they can carry is from the pieces of the host [gcc](#port-gcc)'s `libgcc.a` they link,
  which that port strips.
- **Only the compiler and `libgcc` are installed** (`install-gcc install-target-libgcc`), and the
  info manuals and the `gfdl`, `fsf-funding` and `gpl` pages under `man7` are removed: the host
  gcc installs the same names.
