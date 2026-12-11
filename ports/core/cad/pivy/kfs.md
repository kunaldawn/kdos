## About

Pivy lets a Python program use two C++ libraries: [coin](#port-coin), the Open Inventor
scene-graph library, and [soqt](#port-soqt), its Qt viewer. A scene graph is a tree of objects
that describes a 3D scene, and a binding is the layer that makes a library written in one
language callable from another. Pivy's binding is generated with [swig](#port-swig). In KDOS it
is there for [freecad](#port-freecad), whose workbenches build and change the 3D view through
Pivy's `coin` module.

## Flags

- `-DPyInt_AsLong=PyLong_AsLong` — With the five definitions after it in the same `CXXFLAGS`
  export, maps the Python 2 calls `PyInt_AsLong`, `PyInt_FromLong`, `PyString_Check`,
  `PyString_FromString`, `PyString_AsString` and `PyString_Size` onto their Python 3 equivalents.
  Pivy's typemaps, the rules that tell SWIG how to convert a value between C++ and Python, call
  these names outside their Python 2 branches, and the code SWIG 4.3 and later generates does not
  define them. The flags supply the same mappings SWIG 4.2 made, for the names pivy uses.
- `-DPIVY_USE_QT6=ON` — Build `pivy.gui.soqt` against Qt 6 rather than upstream's default Qt 5.
  It must match the Qt that [soqt](#port-soqt) is built with: SoQt's CMake configuration is found
  first, and pivy then needs the same Qt's widgets.
- `-DDISABLE_SWIG_WARNINGS=ON` — Silence SWIG's warnings while it generates the wrappers, the
  C++ code that sits between Python and the library.
- `-DPython_EXECUTABLE=/usr/bin/python3` — Build and install the modules for the `python3` port.

## Patches

- `swig-4.4-init.patch` — SWIG 4.4 generates a multi-phase module initialisation, whose exec function returns an `int`. The `%init` block in `interfaces/soqt.i` holds code that runs when Python loads the module. When the file emulator fails to start, that block returns `NULL`, the failure value of a single-phase init, and that code lands inside the `int` function. The patch gives it the `SWIG_VERSION` switch `coin.i` already has, returning `-1`, an exec function's failure value, under SWIG 4.4 and later. Under SWIG 4.4 `coin.i`'s own switch returns `0`, an exec function's success value, in the same place; the patch leaves `coin.i` as it is.
