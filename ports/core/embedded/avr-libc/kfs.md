## About

AVR-LibC is the C library for Microchip's 8-bit AVR chips, those of the classic Arduino boards. With it
[gcc-avr](#port-gcc-avr) compiles and links firmware.

## Flags

- `--host=avr`, `--build` — configure stops unless the two differ and the host is an AVR.

## Patches

- `ccp-write-spm-avrtiny.patch` — makes `ccp_write_spm()` write `CCP` with `out` on the reduced AVRtiny core, where `sts` cannot reach it.

## Notes

- `build.sh` unsets the tree's compiler and flags. With `CC` still set, configure stops at "Wrong C
  compiler found; check the PATH!".
- It also deletes `avr-man`, which would open a manual that is not built.
