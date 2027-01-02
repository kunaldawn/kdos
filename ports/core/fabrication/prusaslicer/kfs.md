## About

PrusaSlicer prepares 3D models for filament and resin printers. It builds against the tree's own
libraries, unlike [orcaslicer](#port-orcaslicer), so most patches carry it to their newer versions.

## Flags

- `-DLibBGCode_BUILD_DEPS=OFF` — libbgcode would download heatshrink.
- `-isystem $_deps/include` — `libslic3r_cgal` includes NanoSVG and links nothing that names its
  directory.
- `-DOPENVDB_FIND_MODULE_PATH=/usr/lib/cmake/OpenVDB` — The bundled search for OpenVDB uses the
  port's module first.

## Patches

- `boost-1.87.patch` — Replaces `io_service` and the old resolver calls.
- `boost-1.88.patch` — Includes the version 1 headers of Boost.Process.
- `boost-1.89.patch` — Asks for no `system` library.
- `cgal6.patch` — Takes the `std::optional` that CGAL 6 returns.
- `eigen5.patch` — Accepts Eigen 5, and rewrites libigl's use of `DynamicSparseMatrix`.
- `opencascade-tkdestep.patch` — Links `TKDESTEP`, which replaces five STEP toolkits.
- `serial-unistd.patch` — Includes `<unistd.h>`, not glibc's `<sys/unistd.h>`.

## Notes

- **Three private libraries,** libbgcode, heatshrink and fltk's NanoSVG, are sources, at the commits
  in upstream's `deps/`. Check them at each version.
- **`eigen5.patch` has a wrong hunk.** `igl::slice` assigns to its input. Nothing uses that
  template; fix it if something does.
- **It runs under Xwayland,** because it sets `GDK_BACKEND=x11` itself.
- **Translations** are deleted by `build.sh`; kpkg does not recognise their path.
- **File types.** The entry must name `model/3mf` and `model/obj`. Open With does not resolve the
  aliases upstream uses.
