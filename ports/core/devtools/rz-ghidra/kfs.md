## About

rz-ghidra is the decompiler of Ghidra, the reverse-engineering suite of the United States'
National Security Agency, as a plug-in of [rizin](#port-rizin) and [cutter](#port-cutter). It
holds the C++ half of Ghidra and needs no Java. `pdg` prints a function as C in rizin, and Cutter
lists it as a decompiler.

## Flags

- `-D BUILD_CUTTER_PLUGIN=ON` — Builds the Cutter plug-in beside rizin's.
- `-D CUTTER_INSTALL_PLUGDIR=/usr/lib/cutter/plugins/native` — Where that plug-in goes: the
  directory the Cutter port is built to search. Upstream's default is under the home directory of
  the user who builds.
- `-D BUILD_SLASPECS=ON` — Compiles Ghidra's processor descriptions, which both the decompiler and
  the disassembler read.
- `-D BUILD_SLEIGH_PLUGIN=ON` — Also builds the disassembler that reads them, for processors rizin
  has none for.
- `-D USE_SYSTEM_PUGIXML=ON` — with `-D USE_SYSTEM_ZLIB=ON`: links [pugixml](#port-pugixml) and
  [zlib](#port-zlib) from the tree.
- `-D CMAKE_POLICY_VERSION_MINIMUM=3.5` — The source asks for a CMake policy version the current
  CMake no longer accepts.

## Notes

It is built against one rizin and one Cutter release, so the three are bumped in one change.

`build.sh` deletes `rz_ghidra.pc`. It describes how to link the plug-in, which nothing does, and it
carries an empty version, which the package lint refuses.
