## About

[Open CASCADE Technology]{.idx} is the geometry kernel of the tree's CAD programs: solids, Boolean
operations, meshing, and STEP, IGES and glTF files. [FreeCAD](#port-freecad), [KiCad](#port-kicad),
[netgen](#port-netgen), [gmsh](#port-gmsh), [LibrePCB](#port-librepcb),
[Horizon EDA](#port-horizon-eda) and [PrusaSlicer](#port-prusaslicer) link it.

## Flags

- `-DINSTALL_DIR_SCRIPT=share/opencascade/scripts` — The default puts `env.sh` and its like in
  `/usr/bin`.
- `-DBUILD_MODULE_Draw=OFF` — No Tcl/Tk test shell.
- `-DUSE_XLIB=OFF` — Builds the viewer on EGL; with Xlib it works under X11 only.
- `-DUSE_RAPIDJSON=ON`, `-DUSE_DRACO=ON` — Read and write glTF, compressed meshes included.
- `-DUSE_VTK=OFF` — No bridge to VTK.

## Patches

- `no_mallinfo.patch` — Reports peak memory from `getrusage`; musl has no `mallinfo`.
- `no_feenableexcept.patch` — Meant to limit floating-point traps to glibc; on this release it changes nothing.
- `no_backtrace.patch` — Removes `<execinfo.h>` and the stack trace, which musl lacks.

## Notes

- **Stay on 7.x.** OCCT 8.0 breaks source compatibility and no program above builds against it, so
  the recipe sets `series = 7`.
- The `readelf` line stops a build that did not find [Draco](#port-draco). Its glTF reader could not
  open compressed meshes.
