## About
scikit-build-core is the build backend for Python packages whose compiled part is a CMake project:
it runs [CMake](#port-cmake) and [Ninja](#port-ninja) and packs what they install into a wheel.
[python3-pybind11](#port-python3-pybind11) is one of the ports built through it.

## Notes
The recipe's `runtime = python3-pathspec` line exists because the backend selects the files of
every build with pathspec, imported from `scikit_build_core/build/_file_processor.py`, a submodule
the [run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record
does not read. [python3-pathspec](#port-python3-pathspec) is listed in `ports/buildonly`, the
ports a prebuilt install does not follow a dependency into unless the package's recorded needs
name it. A source build on an installed system is handed a prebuilt scikit-build-core; without the
line it would arrive without pathspec, and the build that called it would stop.
