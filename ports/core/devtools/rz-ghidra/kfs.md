## About
rz-ghidra is Ghidra's decompiler as a plugin of [rizin](#port-rizin), where `pdg` prints a function as
C, and of [cutter](#port-cutter). It needs no Java.

## Flags
- `-D CUTTER_INSTALL_PLUGDIR=/usr/lib/cutter/plugins/native` — Where Cutter looks; the default is in the
  builder's home.
- `-D BUILD_SLASPECS=ON` — The processor descriptions, which the plugins need.
- `-D USE_SYSTEM_PUGIXML=ON` — The port; so for zlib.

## Notes
- **Bump rizin, Cutter and rz-ghidra together.**
- **`rz_ghidra.pc` is deleted**: its empty version fails the package lint.
