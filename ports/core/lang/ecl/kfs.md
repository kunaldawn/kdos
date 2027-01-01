## About

ECL is Embeddable Common Lisp. It translates Lisp to C and compiles that with the system's C
compiler, and it is a shared library that a C program can hold a Lisp in. KDOS builds it for
[maxima](#port-maxima), which it compiles and runs.

## Flags

- `--enable-boehm=system` — The garbage collector is [bdwgc](#port-bdwgc), not the copy in the
  source. `--enable-gmp=system` and `--with-dffi=system` do the same for [gmp](#port-gmp) and
  [libffi](#port-libffi).
- `--enable-libatomic=included` — libatomic_ops, a small library of atomic operations, is not a
  port, so ECL links the copy in its source.
- `--enable-threads=yes` — Threads, which is upstream's default. bdwgc is built with them too, and
  the two must agree.
- `--enable-unicode=32` — A character holds any Unicode code point. This is upstream's default.
- `--enable-c99complex=yes` — Complex floating-point numbers use C's own type instead of a pair.
- `--enable-manual=info` — The manual as an info page, not as HTML.
- `--with-debug-cflags=no` — Leaves `-g` out of the flags ECL records and passes to the C compiler
  for every file it compiles afterwards.
- `--disable-rpath` — ECL otherwise writes `/usr/lib` as an `RPATH` into its library and into every
  file it compiles for the user. The loader looks there anyway.
- `--with-x=no` — No search for X libraries, which nothing in ECL uses but the linker line.

## Notes

ECL records the compiler flags of its own build and uses them for whatever it compiles later, in
[maxima](#port-maxima)'s build and on the user's machine. Compiling a Lisp file therefore needs a
C compiler with its headers, the [`build-tools` group](../../../../docs/kdos/03-architecture/packaging.md#groups).
Without one, ECL still loads and runs Lisp source through its bytecode compiler.
