## About
Yosys synthesises Verilog into a netlist. Verilog is a language for describing digital hardware,
and a netlist is the list of logic cells and the connections between them that the description
turns into. That makes Yosys the first stage of the open FPGA flow, ahead of place-and-route with
[nextpnr](#port-nextpnr), and the engine under formal verification with SBY.

The port installs the `yosys` program, its helper scripts and the technology libraries it maps
designs onto.

## Flags
- `-DYOSYS_USE_BUNDLED_LIBS=OFF` — Link the libraries from the tree rather than the copies in the
  source. It is upstream's default; the recipe states it explicitly.
- `-DYOSYS_WITHOUT_ZLIB=OFF`, `-DYOSYS_WITHOUT_LIBFFI=OFF`, `-DYOSYS_WITHOUT_READLINE=OFF`,
  `-DYOSYS_WITHOUT_TCL=OFF` — Keep four optional features, each of which needs a library:
  compressed file support ([zlib](#port-zlib)), Verilog DPI-C calls into C functions
  ([libffi](#port-libffi)), line editing and history at the prompt ([readline](#port-readline))
  and the Tcl command interface ([tcl](#port-tcl), which also needs
  [libtommath](#port-libtommath)). These are upstream's defaults, stated explicitly.
- `-DYOSYS_WITHOUT_EDITLINE=ON` — Never use editline, another line-editing library, even when it
  is found. readline provides the prompt.
- `-DYOSYS_WITH_PYTHON=OFF` — Build no Python binding (pyosys). It is upstream's default.
- `-DYOSYS_ENABLE_UNIT_TESTS=OFF`, `-DYOSYS_ENABLE_FUNCTIONAL_TESTS=OFF` — Build no tests. Unit
  tests are on by default upstream.
- `-DYOSYS_INSTALL_DRIVER=ON` — Install the `yosys` executable. It is upstream's default, stated
  explicitly.

## Notes
The release archive has no top-level directory: its files sit at the root of the archive.
`build.sh` therefore unpacks it again into `unpacked/` and builds there.

The configure step turns zlib, libffi, readline and Tcl off without an error when it does not
find them, even with the switches above. The loop after it in `build.sh` catches that. It reads
`kernel/yosys_config.h` and stops the build unless each of `YOSYS_ENABLE_ZLIB`,
`YOSYS_ENABLE_LIBFFI`, `YOSYS_ENABLE_READLINE` and `YOSYS_ENABLE_TCL` is defined.

[python3-click](#port-python3-click) is in `depends` for its run time. `yosys-witness`, the tool
that converts and slices the witness traces SBY and `sim` read and write, is a Python program
built on click and imports it on every run.
