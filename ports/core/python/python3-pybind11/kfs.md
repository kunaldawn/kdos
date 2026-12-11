## About
[pybind11]{.idx} is a C++ library for exposing C++ code to Python, so that a Python program can
call it as an ordinary module. It is header-only: it consists of header files that a project
compiles into its own code, with no library of its own to link. It also brings the CMake and
setuptools glue to build such a module.

[matplotlib](#port-matplotlib), [scipy](#port-scipy), [freecad](#port-freecad),
[gnuradio](#port-gnuradio) and the other ports that name it compile their bindings against its
headers. It builds with scikit-build-core, which is the
[python3-scikit-build-core](#port-python3-scikit-build-core) port.
