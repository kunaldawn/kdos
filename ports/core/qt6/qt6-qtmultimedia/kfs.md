## About
Qt Multimedia for Qt 6 is what a Qt program uses for sound and video: audio and video playback,
recording, camera and screen capture, and audio devices. It comes as the QtMultimedia library, its
Qt Quick types and the Qt Spatial Audio module.

Media decoding and encoding go through two media plugins, FFmpeg's and GStreamer's. Audio reaches
the sound server through PipeWire.

## Flags
- `-DFEATURE_ffmpeg=ON` — the FFmpeg media plugin, through [ffmpeg](#port-ffmpeg). Qt loads it
  by default on Linux whenever it is built. It is therefore the backend every Qt program uses
  unless `QT_MEDIA_BACKEND` or the program itself asks for another.
- `-DFEATURE_gstreamer=ON` — the GStreamer media plugin beside it. It is built through
  [gstreamer](#port-gstreamer), [gst-plugins-base](#port-gst-plugins-base) for the `app` and GL
  libraries, and [gst-plugins-bad](#port-gst-plugins-bad) for `gstreamer-play`, which the plugin
  requires. [audiotube](#port-audiotube) stops its configure without the plugin's CMake target,
  `Qt6::QGstreamerMediaPlugin`, and selects that backend at run time. Because the flag is named,
  a missing GStreamer library stops the configure instead of leaving the plugin out.
- `-DFEATURE_pipewire=ON` — PipeWire audio devices and streams, through [pipewire](#port-pipewire).
  At run time Qt picks PipeWire unless `QT_AUDIO_BACKEND` asks for another backend or the
  PulseAudio server it finds is not PipeWire's.
- `-DFEATURE_pulseaudio=ON` — the PulseAudio backend, through [libpulse](#port-libpulse). Qt falls
  back to it when PipeWire is not available.
- `-DFEATURE_alsa=OFF` — no ALSA backend. Upstream marks it experimental, never detects it on its
  own and offers it only without PulseAudio.
- `-DFEATURE_pipewire_screencapture=ON` — screen capture through the desktop portal and a
  PipeWire stream.
- `-DFEATURE_vaapi=ON` — hardware video decoding through [libva](#port-libva), handing frames on
  as dma-bufs.
- `-DFEATURE_linux_v4l=ON` — cameras through Video4Linux, the kernel's interface to video capture
  devices.
- `-DFEATURE_spatialaudio=ON` — with `-DFEATURE_spatialaudio_quick3d=ON`: the Qt Spatial Audio
  module and its Qt Quick 3D types, which is why [qt6-qtquick3d](#port-qt6-qtquick3d) is in
  `depends`.

## Patches
- `select.patch` — adds `#include <sys/select.h>` to the FFmpeg plugin's `qv4l2camera_p.h`, for the `struct timeval` of its `m_firstFrameTime` member.

## Notes
The GStreamer backend plays what the GStreamer element plugins installed beside it can decode.
[gst-plugins-good](#port-gst-plugins-good) and [gst-libav](#port-gst-libav) are not in `depends`,
so a program that selects this backend names them in its own.

Like every Qt 6 module but `qt6-qtbase`, it passes no install paths of its own (see [How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).
