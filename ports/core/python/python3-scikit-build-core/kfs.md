## About

scikit-build-core builds Python packages whose compiled part is a CMake project, such as
[python3-pybind11](#port-python3-pybind11).

## Notes

Keep `runtime = python3-pathspec`. kpkg does not find that import by itself, and
[python3-pathspec](#port-python3-pathspec) is in `ports/buildonly`. Without the line, a prebuilt
scikit-build-core arrives without it, and every build that calls it stops.
