## About

GEGL (Generic Graphics Library) is an image processing engine built around graphs. Each image
operation is a node, and nodes are connected into a graph that the engine runs. It is the engine
under [gimp](#port-gimp): GIMP's filters and tools are graphs of GEGL operations, working in high
bit depth and in the pixel formats of [babl](#port-babl). The port also installs the `gegl`
command, which runs a graph from the command line.

## Flags

- `--wrap-mode=nodownload` — Tells meson never to download a subproject, which is a copy of a
  dependency that meson builds inside the project. GEGL's own source carries poly2tri-c and
  libnsgif under `subprojects/`, and nodownload still allows those copies.
  [libnsgif](#port-libnsgif) is a port and is found first. poly2tri-c is not a port, so it is
  built from its copy.
- `-Dintrospection=true`, `-Dvapigen=enabled` — Generate `Gegl-0.4.gir` and its typelib, the
  files that describe the library's API to other languages, and the bindings for the Vala
  language. [vala](#port-vala) is in `depends` for the Vala bindings.
- `-Drelocatable-bundle=no` — Look for operations and data at the paths compiled in, not relative
  to the running program. Upstream's `platform-default` gives the same on Linux.
- `-Dgdk-pixbuf=enabled`, `-Dgexiv2=enabled`, `-Dlcms=enabled`, `-Dlensfun=enabled`,
  `-Dlibraw=enabled`, `-Dlibrsvg=enabled`, `-Dlibtiff=enabled`, `-Dopenexr=enabled`,
  `-Dcairo=enabled`, `-Dpango=enabled`, `-Dpangocairo=enabled`, `-Dpoppler=enabled`,
  `-Dwebp=enabled` — Use each optional library this build wants. Each is named `enabled` instead
  of upstream's `auto`, so a missing one stops the configure. Together they give the image loaders
  and savers (TIFF, OpenEXR, camera RAW, SVG, PDF, WebP), metadata through
  [gexiv2](#port-gexiv2), colour management through [lcms2](#port-lcms2), lens correction through
  [lensfun](#port-lensfun), and text rendering.
- `-Dlibspiro=enabled` — Add Spiro curves to the `gegl` command's path drawing, through
  [libspiro](#port-libspiro).
- `-Dumfpack=enabled` — Build the `matting-levin` operation, which solves a sparse linear system
  through UMFPACK from [suitesparse](#port-suitesparse). GIMP's foreground select offers it as one
  of its matting engines.
- `-Dopenmp=enabled` — Use OpenMP, a compiler feature that spreads a loop over several processor
  cores, where GEGL's code has it.
- `-Dlibav=disabled` — Build no `ff-load` and `ff-save` operations, which read and write video
  through FFmpeg's libraries. It is upstream's default. With them the library would follow every
  [ffmpeg](#port-ffmpeg) release.
- `-Djasper=disabled` — Build no JPEG 2000 loader through JasPer.
- `-Dlibv4l=disabled`, `-Dlibv4l2=disabled` — Build no video-capture source operations.
- `-Dlua=disabled`, `-Dmrg=disabled`, `-Dsdl1=disabled`, `-Dsdl2=disabled`, `-Dsdl3=disabled` —
  Build no interactive viewer for the `gegl` command and no SDL display operations. mrg is not a
  port.
- `-Dmaxflow=disabled` — Build no operations on top of the maxflow graph-cut library, which is not
  a port.
- `-Dpygobject=disabled` — Build no Python tests through PyGObject.
- `-Dgraphviz=disabled` — Changes nothing in this build. The option is declared in
  `meson_options.txt` and read by no `meson.build`. Graphviz's `dot` is looked up only for the
  documentation, which is off.
- `-Dworkshop=false` — Build none of the experimental operations under `operations/workshop`.
  This is upstream's default.
- `-Dparallel-tests=false`, `-Doperation-test=false` — Settings for the test suite, which is not
  run here.

## Notes

`build.sh` checks its own result after the install. It tests that `matting-levin.so` is in the
package and that the `gegl` program links libspiro, and it fails the build when either is missing.
