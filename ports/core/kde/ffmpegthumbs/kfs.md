## About

ffmpegthumbs makes the small preview pictures (thumbnails) of video files. It is a thumbnailer
for KIO, the KDE library that applications use to reach files. It decodes a frame from a little
way into the video with [ffmpeg](#port-ffmpeg) and draws a film-strip border on it. Dolphin and
the file dialog show the result as the file's preview.

## Flags

- `-D BUILD_FUZZERS=OFF` — Builds no fuzzing targets, the test programs that feed code random
  input to find crashes. This is upstream's default, which the recipe names explicitly.

## Notes

The tarball has no `po/` directory, the place where a KDE project keeps its translations. The
recipe therefore does without the `KF_SKIP_PO_PROCESSING` switch most other KDE recipes pass.
