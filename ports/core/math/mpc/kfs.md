## About

GNU MPC is a library for arithmetic on complex numbers. It works at any precision and rounds
every result correctly. It is built on [mpfr](#port-mpfr) and [gmp](#port-gmp).

Its one user in the base system is [gcc](#port-gcc). The compiler needs MPC to build, and links
it to fold complex-number constants and calls such as `cexp` at compile time, which means it works
out their values itself while compiling. The cross compilers of later phases depend on it for the
same reason.

No phase list names it. `20_selfhost` installs it as gcc's dependency, after MPFR.

The build is upstream's with nothing changed: `--prefix=/usr` and the exported
[release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).

## Notes

`cc1` and `cc1plus`, the compiler's own programs, link `libmpc.so` dynamically: they load it from
the system each time they start. The compiler therefore does not start without this package; see
the note on [gmp](#port-gmp).
