## About
[Avidemux]{.idx} is a video editor for cutting, joining, filtering and re-encoding clips. The port
has the Qt 6 program `avidemux3_qt6` and a command-line one. Avidemux carries its own changed
FFmpeg, separate from the [ffmpeg](#port-ffmpeg) port.

## Flags
- `-DFAKEROOT="$PKG"` — Where the later parts find the first part's headers.
- `-DENABLE_QT6=True` — Build with Qt 6, together with `-DQT6=ON`.
- `-DLIBVA=OFF` — It needs the X11 half of [libva](#port-libva), which KDOS does not build.
- `-DFDK_AAC=OFF` — Its licence would forbid sharing the package.

## Patches
- `no-update-check.patch` — Turns off the check for a new release at each start.
- `ffmpeg-mathops-shift.patch` — Fixes
  [a shift count](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-shift-count-out-of-range-in-inline-assembly)
  that the assembler refuses, in the bundled FFmpeg.
- `musl-glibc-calls.patch` — Replaces two calls that musl lacks.
- `qt6-moc-headers-only.patch` — Gives Qt 6's `moc` only headers.
- `qt6-no-cxx11.patch` — Drops `-std=c++11`, because Qt 6 needs C++17.
- `mp4-menu-sentinel.patch` — Ends a menu list with `{}`, because musl's `NULL` does not fit.
- `x265-stat-filename.patch` — Copies the log name into x265's fixed array.
- `fluxsmooth-table-size.patch` — Makes a table one entry longer, so that the last write stays
  inside.

## Notes
Keep the order of the parts. Each one needs those before it installed in `$PKG`. `QT4` is upstream's
name for any Qt interface.

Name every feature in `_features`, on or off. A missing library otherwise drops its plugin with only
a message.

Upstream's desktop entry runs `avidemux3_qt5`, which is not built, so `build.sh` writes its own.
