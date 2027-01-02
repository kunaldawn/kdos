## About

Glaxnimate is KDE's editor for vector animations. It saves Lottie and animated SVG, and exports GIF
and video through [ffmpeg](#port-ffmpeg).

## Flags

- `-D VERSION_SUFFIX=` — Empty; the default adds `-git-` to the version.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6BreezeIcons=ON` — Compiles [breeze-icons](#port-breeze-icons)
  in; without them the toolbar is blank under some icon themes.

## Notes

- Upstream installs its SVG logo under a `.png` name. `build.sh` makes real PNGs from it, one of
  which replaces that file.
- Do not pass `BUILD_SHARED_LIBS`: the project needs its internal libraries static.
- pybind11 is the copy under `external/QtAppSetup`.
