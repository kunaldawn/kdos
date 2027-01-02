## About

Yosys synthesises Verilog into a netlist, which [nextpnr](#port-nextpnr) places and routes.

## Flags

- `-DYOSYS_WITHOUT_EDITLINE=ON` — [readline](#port-readline) provides the prompt.

## Notes

- configure drops zlib, libffi, readline and Tcl without an error when one is missing. The loop
  after it stops the build.
- Use the release's `yosys.tar.gz`, which carries the abc submodule. It has no top directory, so
  `build.sh` unpacks it again.
- [python3-click](#port-python3-click) is a run-time dependency of `yosys-witness`.
