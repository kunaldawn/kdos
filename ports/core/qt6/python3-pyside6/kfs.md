## About
[PySide6]{.idx} is the Python binding for Qt 6, and [Shiboken6]{.idx} the program that generates it.
[freecad](#port-freecad) is scripted through it, and [falkon](#port-falkon)'s Python plugins need it.

## Flags
- `-DMODULES` — the modules to bind; unset, the package would follow whichever Qt modules are
  installed.
- `-DNO_QT_TOOLS=yes` — do not copy Qt's own programs into `/usr/bin`, where their ports install them.
- `-DNUMPY_INCLUDE_DIR` — build in support for [numpy](#port-numpy) arrays.
- `-DSHIBOKEN_PYTHON_LIBRARIES` — link `libpython`; upstream leaves its symbols to the interpreter.

## Patches
- `pyi-build-tree-shiboken.patch` — finds the `shiboken6` just built when the stubs are written.

## Notes
The generator is the one file that links [clang](#port-clang), so `facet_dev` keeps it out of the
image, and a prebuilt FreeCAD does not bring the compiler. To generate bindings on an installed
machine, run `kdos update install --dev python3-pyside6` and `kdos update install clang`.

`build.sh` installs the build tree's `PySide6Config.abi3.cmake`, with fixed paths, over the installed
one, because Falkon finds the typesystems through it.

It also moves upstream's deployment scripts out of `/usr/bin`, where one would be a command called
`project.py`.
