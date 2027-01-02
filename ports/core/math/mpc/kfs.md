## About
GNU MPC does arithmetic on complex numbers at any precision, on top of [mpfr](#port-mpfr) and
[gmp](#port-gmp). [gcc](#port-gcc) works out complex constants with it.

## Notes
gcc loads `libmpc.so` each time it runs, and does not start without it; see [gmp](#port-gmp).
