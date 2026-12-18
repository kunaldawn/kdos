## About

Krita is a painting program. People use it for digital painting, illustration, comics and
frame-by-frame animation. It has brush engines, layers and masks, colour management through
OpenColorIO and lcms2, pressure-sensitive tablet input, and Python scripting.

The port builds Krita on Qt 6 and the KDE Frameworks, the libraries KDE applications are written
with. It includes Krita's Wayland platform integration and its X11 path, which Krita uses when it
runs under Xwayland. G'MIC-Qt, which Krita can host as a filter plugin, is a separate program and
is not part of this port.

## Flags

- `-D BUILD_WITH_QT6=ON` — Builds against Qt 6 and KF6, the KDE Frameworks for Qt 6. Without it
  the project looks for Qt 5.
- `-D ALLOW_UNSTABLE=QT6` — Accepts a build that upstream marks unstable. Upstream marks the Qt 6
  build that way, and configure, the step where CMake inspects the system and plans the build,
  stops unless this list names `QT6`. Upstream also counts every Qt 6 build as a development
  build, so the splash carries the beta mark and the welcome page shows "DEV BUILD"; no switch
  removes them.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON`, `-D KDE_INSTALL_LIBDIR=lib` — Choose where the files are
  installed. This is the install layout every KDE application here shares (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-D ENABLE_UPDATERS=OFF` — Removes the check for new releases and its notification, which are
  on by default.
- `-D FOUNDATION_BUILD=OFF`, `-D KRITA_ENABLE_PCH=OFF`, `-D BUILD_KRITA_QT_DESIGNER_PLUGINS=OFF` —
  Each of these is upstream's default, written out so the recipe states it. Together they ask for
  an ordinary system install rather than the Krita Foundation's binary release with its extra
  bundled resources, for no precompiled headers, and for no Qt Designer plugins for Krita's
  widgets.
- `-D USE_EXTERNAL_RAQM=OFF` — Builds the copy of Raqm, the text-layout library, that Krita
  carries, rather than fetching one from the network at configure time. This is also upstream's
  default, written out.
- `-D KRITA_QT_HAS_ENTER_LEAVE_PATCH=OFF`, `-D KRITA_QT_HAS_UNBALANCED_KEY_PRESS_RELEASE_PATCH=OFF`,
  `-D KRITA_QT_HAS_UPDATE_COMPRESSION_PATCH=OFF` — Each flag says whether Qt contains one
  particular patch. Krita's own build of Qt carries these patches, and the tree's
  [qt6-qtbase](#port-qt6-qtbase) does not. Krita probes the Qt headers for each one; passing
  `OFF` by name fixes the answer. With the flags off, Krita keeps its own workarounds for
  unbalanced enter and leave events and for unbalanced key presses and releases in non-Latin
  layouts, and it draws the canvas without limiting its updates to the display's frame rate. If a
  flag were `ON` against this Qt, those events would go unhandled.
- `-D KRITA_USE_SURFACE_COLOR_MANAGEMENT_API=ON` — Gives the canvas its own colour space through
  the per-surface colour-management API. Krita's Wayland client for the `color-management-v1`
  protocol generates its code from the protocol XML in the tarball. The default is on whenever
  Qt's Wayland client is found, and `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WaylandClient=ON` makes
  that certain.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translations, because the image is English
  only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WaylandClient=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Quick=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6QuickWidgets=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6QuickControls2=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6DBus=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON` — A `CMAKE_REQUIRE_FIND_PACKAGE_` flag tells CMake
  to treat an optional search for a package as a required one. These require the Qt and KDE parts
  Krita otherwise uses only when present: the Wayland platform plugin, the QML-based touch
  dockers, D-Bus, and KCrash.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_PythonLibrary=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_SIP=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PyQt6=ON` — Require the Python plugin host and the scripts that
  ship with it. They are built through [python3-sip](#port-python3-sip) against
  [python3-pyqt6](#port-python3-pyqt6).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_GSL=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KSeExpr=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_FFTW3=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenColorIO=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_LibMyPaint=ON` — Require the libraries behind filters, layers and
  engines: GSL, the SeExpr fill layer through [kseexpr](#port-kseexpr), FFTW, the OpenColorIO
  display filter, and the MyPaint brush engine through [libmypaint](#port-libmypaint).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenEXR=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_TIFF=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_JPEG=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_GIF=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_HEIF=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenJPEG=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_JPEGXL=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Poppler=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KDcrawQt6=ON` — Require the libraries behind file formats: EXR,
  TIFF, JPEG, GIF, HEIF and AVIF, JPEG 2000, JPEG XL, PDF import through poppler's Qt 6 binding,
  and camera raw import through [libkdcraw](#port-libkdcraw).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Mlt7=ON` — Requires [mlt](#port-mlt), which plays the audio
  track of an animation, with SDL2 for its output.

Upstream makes every one of these searches optional. When a library is missing, Krita is built
without that format, filter or engine, and only the configure summary says so. Once the search is
required, a missing port stops configure instead (see
[A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).

## Notes

WebP and libjpeg-turbo cannot be required the same way. Each of Krita's find modules, the CMake
scripts that locate a library, first searches for a config package, which is a CMake file the
library installs to describe itself. A requirement also applies to that first search, and both
libraries fail it even though they are present. The config files of [libwebp](#port-libwebp) and
[libjpeg-turbo](#port-libjpeg-turbo) reject the components the module asks for (`demux` and
`mux`; `turbojpeg`). They define no result for those components, and the module marks them found
only after the search has returned. When the search is not required, it fails quietly and the
module finds the library another way. As in
[A requirement a find module misreads](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-requirement-a-find-module-misreads),
the two `grep` lines after configure check for them in the generated build instead. One looks for
the WebP import filter's target in `build.ninja`, and the other for `HAVE_JPEG_TURBO` in
`config-jpeg.h`.

`0001-fftw-use-pkgconfig.patch` comments out the config-package search in
`cmake/modules/FindFFTW3.cmake`, so the module finds FFTW through pkg-config, the tool that
reports where an installed library is and how to link it. The FFTW autotools install writes an
`FFTW3Config.cmake` that names targets it never defines, and Krita's find module would take that
file first and fail.

Each import filter installs a hidden desktop entry claiming its format, `image/png`,
`image/jpeg` and the rest. Those entries would make Krita a second handler for every common
picture type. `build.sh` removes those `krita_*.desktop` files and replaces the main entry with
one that claims only Krita's own document type, `application/x-krita`. The brush-preset type that
upstream's entry names is not in the MIME database, the system's list of file types.

The app_id is the name a Wayland window gives the compositor so that the window can be matched to
its desktop entry. `QGuiApplication::setDesktopFileName` makes the Wayland app_id
`org.kde.krita`, which the entry names as `StartupWMClass`; under Xwayland the window class is
`krita`.

`build.sh` installs `/etc/xdg/kritarc`, the system layer under each user's `~/.config/kritarc`.
It holds one key in its unnamed top group, the group Krita's own settings are read from:
`defaultExportMimeType=image/png`, the File Handling page's default export type. When the key is
unset, File > Export opens the KDE file dialog on "All supported formats" with Krita's own `.kra`
as the extension to add, and a name typed as `picture.png` is written as `picture.png.kra`. With
PNG preselected, the name keeps its extension and the PNG options follow. A user who picks another
default in Settings overrides it in their own file.

Krita publishes a release's source tarball in a directory named by its first three version
components: `krita-6.0.5.1.tar.xz` is in `stable/krita/6.0.5/`, and a four-part directory such as
`stable/krita/5.3.4.1/` holds binary builds only. The recipe's `_dir` helper takes those three
components from `$version` with pattern operators, so the `source` line serves a three-part
release and a four-part one alike, and the version checker reads the sibling directories from it.
A two-part version would repeat its last component in `_dir`; Krita publishes none.

`cmake/modules/SIPMacros.cmake` gives the Qt 6 Python bindings the sip ABI version `13.8` against
Qt 6.10 or later. That is the `%MinimumABIVersion` [python3-pyqt6](#port-python3-pyqt6) declares;
a PyQt6 that raises its minimum past 13.8 makes sip refuse to generate the `krita` module until
Krita's own selection follows it.
