## About

xxHash is a fast, non-cryptographic hash. It is built in phase `20_selfhost` because
[binutils](#port-binutils), configured `--with-xxhash`, needs its header. [ccache](#port-ccache) and
[gdb](#port-gdb) link the library.

## Flags

- `LIBXXH_DISPATCH` — Chooses the SSE2, AVX2 or AVX-512 code when a program runs, in the library as
  well as in `xxhsum`. The package itself stays
  [baseline x86-64](../../../../docs/kdos/05-developer/writing-ports.md#every-port).

## Notes

The dispatch code is x86 only and its source stops on any other processor, so `build.sh` sets both
variables from `uname -m`.
