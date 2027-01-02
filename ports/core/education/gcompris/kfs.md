## About
Educational activities for children aged 2 to 10. The word pictures, the English voices and the
background music are in the package, so the activities work without a network.

## Flags
- `-D CMAKE_TOOLCHAIN_FILE="$SRC_ROOT/no-qml-rpath.cmake"` — Turns off Qt's `$ORIGIN` run path. It has
  to be a toolchain file, the one setting of this kind that the nested qml-box2d build receives.
- `-D WITH_DOWNLOAD=OFF` — Leave out the downloader.
- `-D SKIP_TRANSLATIONS=ON` — Build no translations.
- `-D BUILD_SERVER=OFF` — The teachers' server would be built and never installed.
- `-D QML_BOX2D_MODULE=submodule` — Build the physics module from the source, not search for a port.

## Notes
- The release carries `external/qml-box2d` empty, so the module is a second source, at the commit in
  `_box2d`.
- Each `.rcc` pack is listed with its md5 in a `Contents` file beside it. A pack that is not listed is
  not used.
- The voices must be in `voices-ogg`, the format that `COMPRESSED_AUDIO` names.
- `build.sh` writes the menu entry. `StartupWMClass` must stay `org.kde.gcompris`, the window's app_id.
