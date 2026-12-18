## About

AVR-LibC is the C library for Microchip's 8-bit AVR microcontrollers. A microcontroller is a small
computer on one chip, and the chips of the classic Arduino boards are AVRs. A C library is the set
of standard functions and headers every C program is compiled against. This one holds:

- the headers that name every register of every device;
- the start-up code, which runs before a program's `main`;
- `libc.a` and `libm.a` for each core family;
- the `<avr/…>` and `<util/…>` helpers for EEPROM, program-memory strings, interrupts, sleep modes
  and delays.

With it [gcc-avr](#port-gcc-avr) compiles and links firmware, the program that runs on the chip.

Like the picolibc ports for ARM and RISC-V, it is built with the cross compiler, a compiler that
runs on this machine and produces code for another. gcc-avr is built first, without headers, so that
its `libgcc` exists before any C library does.

## Flags

- `unset CC CXX CFLAGS CXXFLAGS LDFLAGS CPPFLAGS` — Clears the tree's native compiler and flags
  before configure runs. The phase environment sets these variables to the host `gcc` and the host's
  flags. avr-libc's configure checks that the compiler it is given targets AVR, and stops at
  "Wrong C compiler found; check the PATH!" when it does not. With the variables gone,
  `--host=avr` picks `avr-gcc`.
- `--host=avr`, `--build` — Make this a cross build for AVR. In configure's terms the build system
  is the machine that compiles and the host is the machine the result runs on. configure stops when
  the two are the same or the host is not an AVR. `--build` is given as `./config.guess` reports it,
  which is the form configure's own error message suggests.
- `--disable-doc` — Leaves the manual unbuilt. That is already the default, and the switch states
  it. Building the manual would need doxygen and fig2dev, and its man pages are made by the same
  pass.

## Patches

- `ccp-write-spm-avrtiny.patch` — `ccp_write_spm()` in `libc/misc/ccp_write_spm.S` writes the configuration change protection signature to the `CCP` register with the `sts` instruction. On the reduced AVRtiny core (`__AVR_TINY__`) the short `sts` reaches only data addresses `0x40` to `0xBF`, and `CCP` is at I/O address `0x3C`. The patch writes it there with `out` on that core and keeps `sts` for every other core.

## Notes

`avr-man` is deleted from the package. It runs `man` against the directory the manual would be
installed in. The manual is not built, so that directory does not exist.
