## About

GCompris is a suite of educational activities for children aged 2 to 10: reading, counting,
telling the time, geography, science experiments, puzzles, games and drawing. It is a Qt Quick
program called `gcompris-qt`; Qt Quick is the part of Qt that draws interfaces written in QML,
Qt's interface language.

The port ships the activities' word pictures, the English voices and the background music with
the program, so the activities that use them work with no network.

## Flags

- `-D CMAKE_TOOLCHAIN_FILE="$SRC_ROOT/no-qml-rpath.cmake"` — Points CMake at a one-line toolchain
  file that `build.sh` writes. The file sets `QT_NO_QML_PLUGIN_RPATH`, which stops Qt giving each
  QML plugin an `$ORIGIN` run path, a library search path stored in the plugin and relative to
  its own directory. The setting is in a toolchain file and not a `-D` switch because the Box2D
  plugin is built as a CMake external project. That project receives from the outer build only
  its toolchain file, `CMAKE_FIND_ROOT_PATH`, `CMAKE_PREFIX_PATH` and build type (see
  [What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
- `-D WITH_DOWNLOAD=OFF` — Builds without the internal downloader, which is on by default. With
  it off, nothing reaches for the network and the settings page offers no download.
- `-D SKIP_TRANSLATIONS=ON` — Does not build the interface catalogues, the files that hold the
  translated text.
- `-D BUILD_SERVER=OFF` — Does not build the teachers' server, which upstream builds by default.
  Upstream packages it only when `PACKAGE_SERVER` is on, and that is off by default, so the
  server would be built and never installed.
- `-D COMPILE_DOC=OFF` — Builds no docbook manual. It is upstream's default.
- `-D QML_BOX2D_MODULE=submodule` — Builds the qml-box2d physics module from
  `external/qml-box2d`. The default, `auto`, uses a system copy when one is found. There is no
  qml-box2d port, so naming the submodule keeps configure from searching.
- `-D COMPRESSED_AUDIO=ogg` — Says the voices and sounds are Ogg Vorbis. It is upstream's default
  on Linux. The download manager looks for the voices under `voices-<format>`, so the value must
  match the `voices-ogg` packs the recipe fetches.

## Notes

qml-box2d is the physics module that several activities import. Upstream keeps it as a git
submodule, and the release archive carries that directory empty. The recipe's second source is
therefore qml-box2d at a pinned commit, named by the recipe's `_box2d`, and `build.sh` copies it
into `external/qml-box2d` before configure. `cmake/box2d.cmake` builds it as an external project
and installs it under `/usr/lib/qml`, which `gcompris-qt` adds to its import path.

The word pictures, the two English voice packs and the background music are `.rcc` resource
files. They are the files the downloader would otherwise fetch on first use. Each is a source of
the recipe, pinned by its date stamp. `build.sh` installs each one under
`/usr/share/gcompris-qt/rcc/data3/<kind>/` and appends its md5 to that directory's `Contents`
file. The download manager reads that list to know what is present.

The menu entry is replaced with one the recipe writes. `gcompris-qt` sets its desktop file name,
and so its Wayland app_id, to `org.kde.gcompris`. The app_id is the name a window announces, and
the entry gives the same name as `StartupWMClass` so that the desktop can match the window to the
entry.
