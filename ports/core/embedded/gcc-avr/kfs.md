## About

GCC for Microchip's 8-bit AVR chips, those of the classic Arduino boards. It is built before
[avr-libc](#port-avr-libc), which needs it.

## Flags

- `--without-headers`, `--with-newlib` — there is no C library for the target yet.
- `--without-isl` — isl is not a port.
- `CFLAGS_FOR_TARGET` — keeps the host's flags, and their `-std`, out of `libgcc`.

## Notes

- The host gcc owns the info manuals and `man7` pages, so `build.sh` deletes them.
- `libgcc` keeps debug information: its makefile adds `-g` last.
