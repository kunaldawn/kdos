## About

Tenacity records and edits audio on many tracks. It is a fork of Audacity 3 on wxWidgets, without
its network features. [audacity](#port-audacity) is the Qt 6 Audacity 4.

## Flags

- `-D CMAKE_SKIP_BUILD_RPATH=ON` — the install copies libraries straight from the build, and their
  `RPATH` would name a build directory, which the package lint refuses.
- `-D SCCACHE=OFF` — use no compiler cache.
- `-D SBSMS=ON` — change the length without the pitch, with [libsbsms](#port-libsbsms); off by
  default.
- `-D FFMPEG=OFF` — Tenacity knows only FFmpeg versions older than the port's, and would never load
  it.

## Notes

- A feature such as `-D ID3TAG=ON` turns itself off when its library is missing, and says so in a
  status line only. Read the configure output after a bump.
- Upstream installs its icons without the `apps/` directory, where nothing finds them. `build.sh`
  moves them.
- `build.sh` writes its own desktop entry, with the app id `tenacity` and no `MimeType`.
