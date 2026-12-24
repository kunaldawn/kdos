## About

kdegraphics-thumbnailers is a set of KIO thumbnailers. A thumbnailer is a plugin that makes the
small preview picture a file manager shows in place of a file's icon, and KIO is the KDE library
that loads these plugins.

The set covers:

- PostScript, PDF and DVI pages, through [ghostscript](#port-ghostscript).
- Blender files, from the preview they carry.
- Camera raw files, through [libkdcraw](#port-libkdcraw) and [libkexiv2](#port-libkexiv2).
- Mobipocket e-book covers, through [kdegraphics-mobipocket](#port-kdegraphics-mobipocket).

## Flags

- `-D DISABLE_BLENDER=OFF` — Builds the Blender thumbnailer, which reads `.blend` files through
  [karchive](#port-karchive). This is upstream's default, which the recipe states explicitly.
- `-D BUILD_FUZZERS=OFF` — Builds no fuzzing targets, the test programs that feed a parser
  random input to find crashes. This is also upstream's default, stated explicitly.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KExiv2Qt6=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KDcrawQt6=ON` —
  Make the configure stop when either library of the raw thumbnailer is missing. Upstream
  builds that thumbnailer only when it finds both.

## Notes

`DISABLE_MOBIPOCKET` is left at its default, off. Under that default upstream requires
QMobipocket6, so a missing [kdegraphics-mobipocket](#port-kdegraphics-mobipocket) stops the
configure.

The PostScript thumbnailer runs `gs`, Ghostscript's command, at run time. For a DVI file it
first converts the file with `dvips`.

The tarball has no `po/` directory, the place a KDE project keeps its translations. The recipe
therefore does without the `KF_SKIP_PO_PROCESSING` switch most other KDE recipes pass.
