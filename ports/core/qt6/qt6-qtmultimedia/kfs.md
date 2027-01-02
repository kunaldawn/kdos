## About
Qt Multimedia gives Qt programs sound, video, cameras and screen capture. It decodes through FFmpeg and
plays through PipeWire.

## Flags
- `-DFEATURE_gstreamer=ON` — build the GStreamer plugin beside FFmpeg's; [audiotube](#port-audiotube)
  does not configure without it.
- `-DFEATURE_alsa=OFF` — no ALSA output, which upstream calls experimental.

## Patches
- `select.patch` — adds the missing `#include <sys/select.h>` to the camera code.

## Notes
A program that selects the GStreamer plugin names [gst-plugins-good](#port-gst-plugins-good) and
[gst-libav](#port-gst-libav) in its own `depends`. This port does not, and the plugin plays only what
the installed elements decode.
