## About

nextpnr places and routes a netlist from [yosys](#port-yosys) on an FPGA. Each chip family is its
own program: `nextpnr-ice40`, `nextpnr-ecp5`, `nextpnr-machxo2` and `nextpnr-generic`.

## Flags

- `-DCMAKE_POLICY_DEFAULT_CMP0167=NEW` — Reads [boost](#port-boost)'s own CMake package. CMake's old
  module looks for a `libboost_system` file, which the port does not install.
- `-DCURRENT_GIT_VERSION="nextpnr-$version"` — Otherwise the version comes from `git describe`.
- `-DARCH="ice40;ecp5;machxo2;generic"` — configure stops without a list; the other families need
  databases that are not ports.
- `-DBUILD_GUI=ON` — The Qt 6 floorplan viewer; it needs `BUILD_PYTHON`.
- `-Dpybind11_DIR="$(python3 -m pybind11 --cmakedir)"` — Finds the
  [python3-pybind11](#port-python3-pybind11) port; otherwise the bundled copy is used, with only a
  status line.
- `-DUSE_OPENMP=ON` — Runs the placer on several cores.

## Notes

- **Rebuild nextpnr when [icestorm](#port-icestorm) or [prjtrellis](#port-prjtrellis) changes.** It
  reads their chip databases at build time and compiles them in, which is why both are in `depends`.
- Keep `-Wl,--strip-debug`. nextpnr sets its own release flags, `-O3 -g`.
- configure stops without [libunwind-nongnu](#port-libunwind-nongnu) on a C library other than
  glibc.
