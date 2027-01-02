## About

[Digital]{.idx} draws and simulates logic circuits, for teaching, and exports VHDL and Verilog. It
is a Java Swing program and runs under Xwayland.

## Flags

- `-implicit:class` — With `-sourcepath`, compiles only the library classes that Digital and XStream
  reach.
- `-proc:none` — Runs no annotation processor.

## Notes

- Upstream's Maven build is not used. Each library is a `-sources.jar` with its own `sha256`, and
  the XML Pull API a git archive.
- **XStream loads its converters by name**, so `build.sh` hands `javac` every XStream file. It
  leaves out those that import a library in `_opt`, which the tree does not carry. When a bump adds
  such an import, add it there.
- slf4j-api's sources carry placeholder binders; `build.sh` replaces them with slf4j-simple's.
- The manifest's revision must stay longer than seven characters. With a shorter one Digital asks
  `api.github.com` for a newer release.
- Some resource names contain spaces, so the list given to `jar` is quoted. It is sorted and dated,
  and the jar is reproducible.
- `StartupWMClass` is the main class with dashes for dots, which is what Swing sets.
