## About

MPFR is a library for floating-point arithmetic at any precision with correct rounding: a program
chooses how precise each number is. It is built on top of [gmp](#port-gmp).

[gcc](#port-gcc) needs it, both to build and to run. The compiler works out floating-point
constants, and calls such as `sin(1.0)`, at compile time through MPFR. [mpc](#port-mpc) is built on
it, and [gawk](#port-gawk) uses it for `gawk -M`.

No phase list names it. `20_selfhost` installs it as a dependency of gcc and gawk.

## Flags

- `--enable-thread-safe` — keeps MPFR's global state in thread-local storage, where each thread
  has its own copy, so threads that use MPFR at the same time do not share it. That state is the
  default precision and rounding mode, the exponent range, the exception flags and the constant
  caches. configure detects thread-local storage by default. Given outright, the flag makes it
  stop with `please configure with --disable-thread-safe` if the compiler's thread-local storage
  does not work, instead of quietly building a library that is not thread-safe.

## Notes

`cc1` and `cc1plus` are the programs inside gcc that compile C and C++. Both link `libmpfr.so`
dynamically, which means they load it each time they start, so the compiler does not start without
this package. See the note on [gmp](#port-gmp).
