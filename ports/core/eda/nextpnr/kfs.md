## About

nextpnr is the place-and-route tool of the open FPGA flow. An FPGA is a chip whose logic is set
by loading a configuration file, called a bitstream. nextpnr takes the netlist that
[yosys](#port-yosys) synthesises, which is a list of logic cells and the connections between
them, and fits it onto the cells and wires of one chip. It writes the configuration that
[icestorm](#port-icestorm) or [prjtrellis](#port-prjtrellis) then packs into a bitstream.

Each chip family is its own program: `nextpnr-ice40`, `nextpnr-ecp5`, `nextpnr-machxo2` and
`nextpnr-generic`. Each carries its family's chip database compiled into the binary.

## Flags

- `-Wl,--strip-debug` — Drop debug sections at the link. nextpnr's `CMakeLists.txt` sets its own
  `CMAKE_CXX_FLAGS_RELEASE` to `-O3 -g`, so a release build compiles every object with DWARF,
  the data a debugger reads. No port ships it (see
  [What kpkg does around build.sh](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
- `-DCMAKE_POLICY_DEFAULT_CMP0167=NEW` — Make `find_package(Boost)` read the `BoostConfig.cmake`
  package that [boost](#port-boost) installs instead of CMake's old FindBoost module. FindBoost
  looks for a `libboost_system` library file. The boost port installs Boost.System as headers
  only, so the module reports the component missing.
- `-DCURRENT_GIT_VERSION="nextpnr-$version"` — Set the version string the programs print. Unset,
  `common/CMakeLists.txt` runs `git describe` in the source tree, which is no checkout here.
- `-DARCH="ice40;ecp5;machxo2;generic"` — Name the families to build. The cache variable is empty
  upstream, and configure stops until it names at least one. `ice40` reads icestorm's database
  and `ecp5` and `machxo2` read prjtrellis's. nexus, mistral and himbaechel are left out, because
  their databases come from projects that are not ports: nexus's from prjoxide, mistral's from
  the mistral source tree, and each himbaechel micro-architecture's from its own project (apicula
  for Gowin, Project Peppercorn for GateMate, prjbeyond for NG-Ultra, prjxray for Xilinx).
- `-DMACHXO2_DEVICES="1200;6900"` — Name the MachXO2 and MachXO3 parts whose chip database is
  compiled in. This is upstream's default pair. A design for any other part of that family finds
  no database.
- `-DBUILD_GUI=ON` — Build the Qt 6 floorplan viewer, `nextpnr-<arch> --gui`. It draws the design
  over the fabric as it is packed, placed and routed. Off by default upstream. It needs
  `BUILD_PYTHON`, and configure stops without it.
- `-DBUILD_PYTHON=ON` — Embed Python, through pybind11, for the `--pre-pack`, `--post-route` and
  `--run` scripts. It is upstream's default, and the GUI requires it.
- `-Dpybind11_DIR="$(python3 -m pybind11 --cmakedir)"` — Point `find_package(pybind11 CONFIG)` at
  the [python3-pybind11](#port-python3-pybind11) port, which keeps its CMake package inside
  `site-packages`. Without it the search finds nothing and configure falls back to the copy in
  `3rdparty/pybind11` with only a status line.
- `-DBUILD_RUST=OFF` — No Rust integration. It is upstream's default.
- `-DUSE_OPENMP=ON` — Parallelise the analytic placer with OpenMP (gcc's libgomp), so it uses
  several processor cores. Off by default upstream.
- `-DICESTORM_INSTALL_PREFIX=/usr` — Say where icestorm's chip database is read from at build
  time. The default is the install prefix, which is also `/usr`, unless an
  `ICESTORM_INSTALL_PREFIX` variable is in the environment. Naming it makes the environment
  irrelevant.
- `-DTRELLIS_INSTALL_PREFIX=/usr` — The same for prjtrellis's database and its Python library.

## Notes

The chip databases are read when nextpnr is built, not when it runs. That is why
[icestorm](#port-icestorm) and [prjtrellis](#port-prjtrellis) are in `depends` of a program that
links neither. A database that changes after nextpnr is built reaches it only through a rebuild of
nextpnr.

On a C library other than glibc, configure stops when libunwind is missing, GUI or not. The
[libunwind-nongnu](#port-libunwind-nongnu) port is in `depends` for that.

nextpnr installs no menu entries, so `build.sh` writes two, for ice40 and ecp5, each running
`nextpnr-<arch> --gui`. machxo2 and generic have none: machxo2 needs a `--device`, and generic has
no device until a Python script describes one.
