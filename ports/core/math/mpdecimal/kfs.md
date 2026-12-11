## About

mpdecimal is a C library for arbitrary-precision decimal floating-point arithmetic, rounded
correctly. "Decimal" means it calculates in base ten, the way people write numbers, and
"arbitrary-precision" means a number can carry as many digits as the program asks for. The library
is a complete implementation of IBM's General Decimal Arithmetic Specification.

The package installs two libraries: `libmpdec`, the C library, and `libmpdec++`, a C++ wrapper
around it. Each comes with a `.pc` file, the short description that `pkg-config` reads to tell
another build how to compile and link against a library.

In KDOS it exists for one consumer. The [python3](#port-python3) port links its `_decimal` module,
the C implementation of Python's `decimal`, against `libmpdec`. CPython carries a copy of the
library in its own source tree, `Modules/_decimal/libmpdec`. python3 is configured with
`--with-system-libmpdec` so that the module uses this port's shared library instead.

This port is built with upstream's defaults: its configure line names only the prefix.

## Notes

python3's configure does not stop when it cannot find this library. It warns, "no system libmpdec
found; falling back to bundled libmpdec", and compiles the copy from its own source into `_decimal`.
A python3 built without this port installed first therefore still works, and its build does not
fail, but it carries the bundled copy.

The `depends` line of python3 names `mpdecimal`, so the phase installs it first. To confirm that a
build used it, look at `_decimal`'s `.so` under `/usr/lib/python3.*/lib-dynload` with `readelf -d`.
It should have a `NEEDED` entry naming `libmpdec`; a `NEEDED` entry is how a compiled file records
a shared library that must be loaded with it.
