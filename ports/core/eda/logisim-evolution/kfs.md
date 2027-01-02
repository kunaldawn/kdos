## About

[Logisim-evolution]{.idx} draws and simulates logic circuits, and exports VHDL and Verilog for FPGA
boards. It is a Java Swing program and runs under Xwayland.

## Flags

- `-processorpath build/proc` — Runs the processor that writes the service files through which
  SwingX finds its look and feel.
- `-implicit:class` — With `-sourcepath`, compiles only the library classes Logisim reaches.
- `--enable-native-access=ALL-UNNAMED` — Silences the JDK's warning, as upstream's launcher does.

## Patches

- `colorpicker-no-lombok.patch` — Writes out the code Lombok's annotations would generate.
- `javahelp-no-awt-peer.patch` — Removes an import of a package the JDK does not export.

## Notes

- Upstream's Gradle build is not used. Each library is a `-sources.jar` with its own `sha256`, and
  JavaHelp a git archive.
- **Libraries that load classes by name are compiled whole**: FlatLaf, RSyntaxTextArea, JavaHelp,
  SwingX's plaf and slf4j-simple. A new one must join that `find`, or the program fails only when it
  runs.
- Delete every `module-info.java`: one of them turns the whole compile into that module.
- `build.sh` writes `BuildInfo.java` in place of a Gradle task. Compare it with the task at each
  bump.
- Some resource names contain spaces, so the list given to `jar` is quoted.
- `StartupWMClass` is the main class with dashes for dots, which is what Swing sets.
