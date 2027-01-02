## About
ECL is Embeddable Common Lisp, which translates Lisp to C. KDOS builds it for [maxima](#port-maxima).

## Flags
- `--enable-boehm=system`, `--enable-gmp=system`, `--with-dffi=system` — The ports, not the source's copies.
- `--enable-libatomic=included` — libatomic_ops is not a port.
- `--with-debug-cflags=no` — Keeps `-g` out of the flags ECL records.

## Notes
- **ECL records its build's compiler flags** and uses them for every Lisp file compiled later, in maxima's
  build and on the user's machine.
- **Compiling Lisp needs the [`build-tools` group](../../../../docs/kdos/03-architecture/packaging.md#groups).**
  Without it ECL only interprets.
