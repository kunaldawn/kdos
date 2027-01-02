## About
Cutter is the window of [rizin](#port-rizin): disassembly, control-flow graphs, a debugger and Python
scripting. [rz-ghidra](#port-rz-ghidra) adds Ghidra's decompiler.

## Flags
- `-D CUTTER_USE_BUNDLED_RIZIN=OFF`, `-D CUTTER_USE_ADDITIONAL_RIZIN_PATHS=OFF` — The rizin port, on the
  system's paths only.
- `-D CUTTER_ENABLE_PYTHON=ON`, `-D CUTTER_ENABLE_PYTHON_BINDINGS=ON` — The Python console, and the `cutter`
  module that a Python plugin imports.
- `-D CUTTER_ENABLE_KSYNTAXHIGHLIGHTING=ON`, `-D CUTTER_ENABLE_GRAPHVIZ=ON` — Required; upstream takes each
  only when it finds it.
- `-D CUTTER_ENABLE_DEPENDENCY_DOWNLOADS=OFF` — Downloads nothing.
- `-D CUTTER_EXTRA_PLUGIN_DIRS=/usr/lib/cutter/plugins` — Where compiled plugins such as rz-ghidra's go; the
  program otherwise looks only under `share`.

## Notes
Bump Cutter, rizin and rz-ghidra together. Rizin's library interface changes in every minor version,
and each Cutter is written for one of them.
