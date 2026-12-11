## About
scikit-build-core is a build backend, the library that turns a Python project's source into an
installable package. It is for Python packages whose compiled part is a CMake project. It runs
[CMake](#port-cmake) and [Ninja](#port-ninja) and packs what they install into a wheel, Python's
built package format. [python3-pybind11](#port-python3-pybind11) is one of the ports built through
it.

## Notes
The recipe has a `runtime = python3-pathspec` line. A `runtime =` line names a port the package
loads at run time in a way kpkg cannot find for itself. Three facts together make the line
necessary:

- The backend selects the files of every build with pathspec. It imports pathspec from
  `scikit_build_core/build/_file_processor.py`, a submodule that the
  [run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record
  does not read. That record is what kpkg measures and stores about a package's needs when it
  installs it.
- [python3-pathspec](#port-python3-pathspec) is listed in `ports/buildonly`, the list of ports
  a build needs and a running system does not. A prebuilt install does not follow a dependency
  into a port on that list unless the package's recorded needs name it.
- A source build on an installed system is handed a prebuilt scikit-build-core.

Without the line, that prebuilt scikit-build-core would arrive without pathspec, and the build
that called it would stop.
