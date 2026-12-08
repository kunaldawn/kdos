## About
[OpenSCAD]{.idx} is a solid 3D modeller in which the model is a program. You write a script of
primitives, transformations and boolean operations. OpenSCAD previews it with OpenCSG, renders it
to a mesh with the Manifold or CGAL geometry kernels, and exports the result as STL, 3MF, OFF,
DXF or SVG.

The port builds the Qt 6 editor and viewer, `openscad`. It builds from a commit of upstream's
main branch, and fetches the three submodules it needs as sources of their own. A submodule is
another git repository that a project pulls in at a fixed commit.

## Flags
- `-DOPENSCAD_VERSION=$version` — sets the version the program reports. A release tarball carries
  it in `VERSION.txt`. A commit archive has none, and without the switch
  `cmake/Modules/openscad_version.cmake` takes the date of the build, so two builds of one recipe
  would report different versions.
- `-DOPENSCAD_COMMIT=${_commit:0:9}` — sets the commit shown beside the version. Upstream reads
  it from `COMMIT.txt` or from `git log`, and the unpacked archive has neither.
- `-DUSE_QT6=ON` — builds the interface on Qt 6, and `-DHEADLESS=OFF` keeps the GUI. Both are
  upstream's defaults, which the recipe writes out.
- `-DEXPERIMENTAL=OFF` — leaves out the features upstream marks experimental. It is upstream's
  default, written out.
- `-DENABLE_TESTS=OFF` — skips the test suite, which upstream configures by default.
  `-DENABLE_GUI_TESTS=OFF` likewise leaves out the special test build of the GUI.
- `-DENABLE_PYTHON=OFF` — builds no embedded Python interpreter, an experimental feature that is
  off by default upstream.
- `-DOFFLINE_DOCS=OFF` — does not download the manual at build time. The build has no network,
  so it could not. It is upstream's default, written out.
- `-DUSE_CCACHE=OFF` — does not wrap the compiler in ccache, a tool that caches compiler output.
  Upstream wraps it by default when it finds ccache.
- `-DUSE_GLAD=ON` — loads OpenGL entry points with GLAD, the loader in OpenSCAD's own tree, and
  with `-DUSE_GLEW=OFF` not with GLEW. A loader is the code that looks up the OpenGL functions
  the graphics driver provides. Left unset, upstream picks GLAD unless the OpenCSG it finds is
  older than 1.6. An OpenCSG older than 1.6 links [glew](#port-glew) whatever the two switches
  say, because that OpenCSG itself loads OpenGL through GLEW. The [opencsg](#port-opencsg) port
  is newer, so the program carries GLAD alone.
- `-DENABLE_EGL=ON` — compiles the EGL and, with `-DENABLE_GLX=ON`, the GLX ways of making an
  offscreen OpenGL context, which is what command-line rendering draws into when there is no
  window. Each is used only when CMake finds it. Both are upstream's defaults.
- `-DENABLE_CGAL=ON` — builds both geometry kernels, CGAL and, with `-DENABLE_MANIFOLD=ON`,
  Manifold. Both are upstream's defaults.
- `-DUSE_BUILTIN_MANIFOLD=OFF` — links the [manifold](#port-manifold) port instead of the
  `submodules/manifold` copy, and with `-DUSE_BUILTIN_CLIPPER2=OFF` the
  [clipper2](#port-clipper2) port instead of `submodules/Clipper2`. Upstream's default for both
  is the submodule, and the commit archive carries both submodule directories empty.
- `-DUSE_BUILTIN_OPENCSG=OFF` — links the [opencsg](#port-opencsg) port. It is upstream's
  default.
- `-DUSE_MIMALLOC=ON` — replaces `malloc`, the C library's memory allocator, with mimalloc. It is
  upstream's default. The mimalloc it uses is the submodule, which the recipe fetches at the
  commit upstream pins. It is built as a static library and overrides the allocator for the
  whole program.
- `-DENABLE_CAIRO=ON` — builds the PDF export, which draws through Cairo
  (`src/io/export_pdf.cc`). Upstream's default is `AUTO`, which uses Cairo only if it finds it.
  `ON` makes a missing [cairo](#port-cairo) a configure error.
- `-DENABLE_HIDAPI=ON` — builds the HIDAPI input driver, which talks to a 3D mouse directly
  rather than through a daemon (a background service). `ON` makes it a hard requirement instead
  of upstream's `AUTO`.
- `-DHIDAPI_INCLUDE_DIR="$(pkg-config --variable=includedir hidapi-hidraw)/hidapi"` — with
  `-DHIDAPI_LIBRARY=…`, points the HIDAPI driver at the hidraw backend. Upstream's
  `FindHidAPI.cmake` looks for the pkg-config names `hidapi` and `hidapi-libusb` and the
  libraries of those names. The [hidapi](#port-hidapi) port builds only `libhidapi-hidraw`, so
  the finder alone does not find it.
- `-DENABLE_SPNAV=ON` — builds the libspnav input driver, for 3D mice through the `spacenavd`
  daemon. `ON` makes it required instead of `AUTO`.
- `-DENABLE_QTDBUS=ON` — builds the D-Bus input driver, which upstream describes as "not for
  actual devices but for remote control": another program zooms, rotates and moves the view over
  D-Bus, the message bus desktop programs use to talk to each other. It is upstream's default on
  a GUI build.
- `-DENABLE_GAMEPAD=OFF` — builds no gamepad input driver. It exists only on Qt 5
  (`Qt5Gamepad`), and upstream stops the configure with an error if it is `ON` on Qt 6.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_Lib3MF=ON` — makes a missing [lib3mf](#port-lib3mf) a configure
  error, so the 3MF import and export cannot drop out. It is upstream's default, written out.

## Notes
The source is the archive of one commit (`_commit` in the recipe), not a release tarball, so
every git submodule is an empty directory in it. Three of them are needed and are not ports:

- `sanitizers-cmake`, whose CMake module upstream loads with `find_package(Sanitizers)` on every
  build, sanitising or not (a sanitizer is a compiler option that adds run-time checks for
  memory errors and similar bugs);
- `mimalloc`;
- `libraries/MCAD`, the OpenSCAD part library installed for scripts to `use`.

Each is its own `source =` line, pinned to the submodule commit upstream records (`_sancommit`,
`_micommit`, `_mcadcommit`), and the first lines of `build.sh` replace the empty directories with
them. When you bump the version, read the new commit's submodule pins and update all three. The
other submodules, Manifold, Clipper2 and OpenCSG, stay empty, because the switches above take all
three from ports.

The build removes two things from the installed resources:

- `locale` holds the translations, which the tree's
  [language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
  would remove in any case.
- `fonts/Liberation-2.00.1` is upstream's copy of the Liberation faces. The
  [font-liberation](#port-font-liberation) port, in `depends`, installs them system-wide, and the
  `10-liberation.conf` OpenSCAD keeps beside them still makes Liberation the default face for
  text in a model.
