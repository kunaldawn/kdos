## About

GCC for bare-metal RISC-V, from `rv64gc` down to `rv32i`. It is built before
[picolibc](#port-picolibc-riscv64-unknown-elf), which
[libstdcxx-riscv64-unknown-elf](#port-libstdcxx-riscv64-unknown-elf) then needs.

## Flags

- `--without-headers`, `--with-newlib` — there is no C library for the target yet.
- `--with-abi=lp64d`, `--with-arch=rv64gc` — what the compiler builds for when not told.
- `--without-isl` — isl is not a port.
- `CFLAGS_FOR_TARGET` — keeps the host's flags, and their `-std`, out of `libgcc`.

## Notes

- The host gcc owns the info manuals and `man7` pages, so `build.sh` deletes them.
- `libgcc` keeps debug information: its makefile adds `-g` last.
