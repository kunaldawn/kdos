## About

Verilator compiles Verilog and SystemVerilog into a C++ model that a test bench drives, and lints
the source.

## Flags

- `--with-solver='z3 --in'` — The solver for constrained randomisation, [z3](#port-z3).
- `--disable-jemalloc`, `--disable-tcmalloc` — Otherwise configure links whichever it finds.
- `OBJCACHE=ccache` — Compiles through ccache.

## Notes

- `help2man` has no switch. Without it the build exits 127 at `verilator_gantt.1`.
- Keep `-Wl,--strip-debug`: `verilator_bin_dbg` is built with `-ggdb`.
