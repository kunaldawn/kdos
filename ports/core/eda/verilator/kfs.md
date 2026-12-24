## About
Verilator compiles synthesisable Verilog and SystemVerilog into a C++ model of the design, which a
test bench written in C++ then drives, and lints the source on the way.

## Flags
- `autoconf` — Regenerates `configure` from the release's `configure.ac`.
- `--with-solver='z3 --in'` — The SMT solver the constrained-randomisation support runs,
  [z3](#port-z3) reading its problem on standard input.
- `--disable-jemalloc`, `--disable-tcmalloc` — Leave the allocator to musl rather than link a
  faster one when configure finds it.
- `OBJCACHE=ccache` — Compile through ccache, as the rest of the tree does.
- `-Wl,--strip-debug` — Drop the debug sections at link time, including those of the `-ggdb`
  objects `verilator_bin_dbg` is linked from.
