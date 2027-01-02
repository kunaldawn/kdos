## About

setuptools builds many of the `python3-*` ports, and [meson](#port-meson). It also gives programs
the `distutils` module that Python no longer has. It has no `pkg_resources`, so a program that
imports that fails.

## Flags

- `-o 0` — With `-o 1` and `-o 2`, write bytecode for all three levels. No installer does it here,
  and a user cannot write it into `/usr/lib` later.
- `-d` — Record the installed path in the bytecode, not the staging one.

## Notes

- **It is built before pip,** so `build.sh` calls its own build function and unpacks the wheel with
  `zipfile`.
- **The `.exe` files** are Windows launchers, and are deleted.
