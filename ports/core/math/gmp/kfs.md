## About
GMP does arithmetic on numbers of any size. [gcc](#port-gcc) works out constant expressions with it, through
[mpfr](#port-mpfr) and [mpc](#port-mpc). `20_selfhost` builds it ahead of gcc. The bootstrap compiler in
[Part III](../../../../docs/kfs/03-bootstrap/100-gcc.md) has a copy of its own.

## Flags
- `--enable-cxx` — Also builds `libgmpxx`, for C++.
- `--enable-fat` — Holds the routines of every x86 processor and picks one when it runs. Without it GMP is built
  for the build machine's processor; see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).

## Notes
gcc loads `libgmp.so`, `libmpfr.so` and `libmpc.so` each time it runs. A root without one of them, or with an
incompatible one, cannot compile anything.
