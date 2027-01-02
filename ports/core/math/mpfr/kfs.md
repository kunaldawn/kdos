## About
MPFR does floating-point arithmetic at any precision, on top of [gmp](#port-gmp). [gcc](#port-gcc) works out
constants such as `sin(1.0)` with it, and [gawk](#port-gawk) uses it for `gawk -M`.

## Flags
- `--enable-thread-safe` — Stops configure when this cannot work, where the default would build without it.

## Notes
gcc loads `libmpfr.so` each time it runs, and does not start without it; see [gmp](#port-gmp).
