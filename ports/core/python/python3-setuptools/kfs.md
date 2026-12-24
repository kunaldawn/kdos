## About

setuptools is a build backend for Python packages, the library that turns a project's source tree
into a wheel. A wheel is Python's built package format, an archive that an installer unpacks.
setuptools is the `setup.py` and `setuptools.build_meta` machinery, and it builds C extensions on
the way.

It also provides a `distutils` module for programs that import one, which Python's own standard
library does not include. The module is `setuptools/_distutils`, and the `_distutils_hack` shim
puts it where a program expects to find `distutils`. It does not provide `pkg_resources`; a program
that imports it fails at run time.

Many `python3-*` ports in the tree build with it. So does [meson](#port-meson), which
`30_foundation` installs with pip once this port and [python3-pip](#port-python3-pip) are in place.

This port is built before pip exists. It needs nothing but the interpreter to build itself,
because the libraries it uses (packaging, wheel, platformdirs, tomli, jaraco's and the rest) are
vendored inside it, under `setuptools/_vendor`. So `build.sh` does not use pip. It does the
installer's work in three steps:

1. It calls setuptools' own PEP 517 hook, `build_meta.build_wheel`, from the source directory.
   PEP 517 is the Python standard for how an installer calls a build backend.
2. It unpacks the resulting wheel into the interpreter's `purelib` directory inside `$PKG`, with
   the standard library's `zipfile` module.
3. It compiles the bytecode itself. Bytecode is the compiled form of a Python source file, which
   the interpreter loads from a `.pyc` file.

[python3-pip](#port-python3-pip) depends on this port, and every later Python port that installs
with pip comes after both.

## Flags

- `-o 0` — with `-o 1` and `-o 2`, makes `compileall` write bytecode for all three optimisation
  levels: the plain `.pyc`, and the `.opt-1.pyc` and `.opt-2.pyc` that `python3 -O` and `-OO`
  load. A wheel carries no bytecode, and an installer such as pip would normally compile it. Here
  nothing else does. A package without the `.pyc` files would have Python try to write them into
  `/usr/lib` at run time, where an ordinary user cannot write.
- `-d` — sets the directory recorded in each `.pyc` as the location of its source. The recipe
  gives the installed path under `/usr`, not the `$PKG` staging path the files are compiled in,
  so that tracebacks name the real file.

## Notes

The source carries Windows launcher executables, `cli*.exe` and `gui*.exe`. setuptools copies them
next to the console scripts it installs on Windows. `build.sh` deletes them from the package,
because nothing on Linux runs them.
