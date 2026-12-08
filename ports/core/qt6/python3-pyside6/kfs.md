## About
[PySide6]{.idx} is the Qt Company's set of Python bindings for Qt 6. Bindings are the glue that
lets a program written in one language, here Python, call a library written in another, here the
C++ of Qt. [Shiboken6]{.idx} is the binding generator they are made with: the program that writes
that glue.

The port builds both from one source tree. It installs:

- the `PySide6` and `shiboken6` Python packages;
- the libraries `libpyside6` and `libshiboken6`;
- the `shiboken6` generator;
- their headers, CMake packages and `pkg-config` files.

Two programs in KDOS need it. It is FreeCAD's scripting interface. Falkon's Python plugin support
(`PyFalkon`), which Falkon's recipe makes required, is built against it.

## Flags
- `-DMODULES` — the list of Qt modules to generate bindings for. When it is left unset, upstream
  builds every essential module and every optional one it finds installed. When it is set, every
  module in the list is required. KDOS fixes the list so that the set of bindings does not grow or
  shrink with whichever Qt modules happen to be installed when the port is built. The list holds
  what FreeCAD imports and the rest of qtbase. It also holds `WebEngineCore` and
  `WebEngineWidgets`, whose typesystems Falkon's `PyFalkon` plugin loads, and `WebChannel`, which
  upstream's `WebEngineCore` binding depends on. The matching Qt ports are in `depends`.
- `-DNO_QT_TOOLS=yes` — stops pyside-tools from copying Qt's own `uic`, `rcc`, `designer`,
  `lupdate`, `qmllint` and the other Qt programs into `/usr/bin` beside its `pyside6-*` wrappers.
  KDOS already has those programs: [qt6-qtbase](#port-qt6-qtbase) and
  [qt6-qttools](#port-qt6-qttools) install them.
- `-DNUMPY_INCLUDE_DIR` — the directory of numpy's C headers. `build.sh` reads it from the
  installed [numpy](#port-numpy). With it, `libshiboken` is compiled with `HAVE_NUMPY` and can
  convert numpy arrays. Without it, CMake reports "NUMPY not found" and builds without that
  support.
- `-DSHIBOKEN_PYTHON_LIBRARIES` — the libraries `libshiboken` links for the Python C API. Here it
  is the output of `pkg-config --libs python3-embed`, which is the flags for `libpython`. Upstream
  leaves it empty except on Windows. When it is empty, the Python symbols are resolved from the
  interpreter that loads the module. When it is set, `libshiboken` and everything linked to it
  carries a dependency on `libpython`.
- `-DBUILD_TESTS=OFF` — skips shiboken's and PySide's test suites, which upstream builds by
  default.
- `-DCMAKE_SKIP_INSTALL_RPATH=ON` — installs the libraries and modules without the run path
  upstream sets. A run path is a list of directories, stored in a binary, where the loader looks
  for the libraries that binary needs. Upstream's names `$ORIGIN`, the Qt library directory and
  the `shiboken6` package directory. KDOS does not need it, because everything they link is in
  `/usr/lib`.
- `-DPython_EXECUTABLE=/usr/bin/python3` — the interpreter that CMake's `FindPython` uses. KDOS
  names it rather than letting CMake search for one, so the modules are built for the tree's
  Python.

## Patches
- `pc-dirs.patch` — corrects two paths in `pyside6.pc.in`, the template of the `pkg-config` file. It makes `libdir` absolute (`@LIB_INSTALL_DIR@` is the relative `lib`). It also points `includedir` at `/usr/include/PySide6`, where the install step puts `libpyside`'s headers, instead of `/usr/PySide6/include`, which does not exist.
- `pyi-build-tree-shiboken.patch` — adds the build tree's `sources` directory to the `--sys-path` of the step that writes each module's `.pyi` stub. That step imports the module just built, and the module imports `shiboken6`. Upstream looks for `shiboken6` in the installed site-packages, but in a build of both packages from one tree it is in the build tree's `sources` directory and is not installed yet.

## Notes
The generator needs libclang, the parser it reads Qt's headers with. The `shiboken6_generator`
CMake project reads `LLVM_INSTALL_DIR=/usr` from the environment and puts it first on
`CMAKE_PREFIX_PATH` to find libclang.

The `shiboken6` generator is the one file of the package that links libclang, and
`facet_dev = usr/bin/shiboken6` puts it in the development
[facet](../../../../docs/kdos/06-reference/glossary.md#facet), a part of a package that the
image does not install. The run-time bindings (`libpyside6`, `libshiboken6` and the Python
modules) load no clang. So the package's measured run-time needs, and its
[binhost](../../../../docs/kdos/06-reference/glossary.md#binhost) `N:` line, name no `clang`, and
a prebuilt Falkon or FreeCAD does not install the compiler.

A machine installed from prebuilt packages that generates bindings needs both halves:

- `kdos update install --dev python3-pyside6` restores the generator;
- `kdos update install clang` installs the libclang it loads, without which it does not start.

A source build of a port that depends on PySide6 installs both, as it installs every declared
dependency.

`ninja` runs with `PYTHONPATH` set to the build tree's `sources` directory for the same reason as
the `.pyi` patch: the build imports the `shiboken6` package it has just built.

The install step puts a `PySide6Config.abi3.cmake` in `/usr/lib/cmake/PySide6`. That file computes
the `PySide6` package, typesystem and glue directories relative to its own location. `build.sh`
installs the copy configured in the build tree over it, which spells the same three directories as
absolute paths under `/usr`. A CMake project that uses `find_package(PySide6)` (Falkon is one)
reads `PYSIDE_TYPESYSTEMS` and `PYSIDE_GLUE` from this file to find the typesystems under
`/usr/share/PySide6`.

pyside-tools installs its deployment scripts, `deploy.py`, `project.py` and the rest, with their
`_lib` directories, straight into `/usr/bin`. `build.sh` moves them into the `scripts` directory of
the `PySide6` package, so that generic names such as `project.py` are not commands on the `PATH`.
