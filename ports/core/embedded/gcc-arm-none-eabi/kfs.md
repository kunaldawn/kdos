## About

GCC for bare-metal ARM: Cortex-M and Cortex-R. It is built before
[picolibc](#port-picolibc-arm-none-eabi), which [libstdcxx-arm-none-eabi](#port-libstdcxx-arm-none-eabi)
then needs.

## Flags

- `--without-headers`, `--with-newlib` — there is no C library for the target yet.
- `--with-multilib-list=rmprofile` — a `libgcc` for each Cortex-M and Cortex-R variant.
- `--without-isl` — isl is not a port.
- `CFLAGS_FOR_TARGET` — keeps the host's flags, and their `-std`, out of `libgcc`.

## Notes

- The host gcc owns the info manuals and `man7` pages, so `build.sh` deletes them.
- `libgcc` keeps debug information: its makefile adds `-g` last.
