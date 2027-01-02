## About

Horizon EDA designs circuit boards: schematics, layout, and Gerber, ODB++, PDF and STEP export.
Every part comes from a pool, which you download in the program. It reads STEP models through
[opencascade](#port-opencascade).

## Notes

- `podofo-1.patch` is upstream's commit; the tree's podofo is 1.x. Delete it when a release has it.
- `app-id.patch` gives the manager and the editor the desktop entry's name as app id, the only name
  by which KWin finds the icon.
- [cmake](#port-cmake) is in `depends` of this meson build because OpenCASCADE is found through its
  CMake package.
- The `grep` line fails the build when [libspnav](#port-libspnav) was not found. Upstream drops 3D
  mouse support without a word.
