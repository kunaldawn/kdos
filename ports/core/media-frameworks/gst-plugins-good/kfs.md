## About

These are GStreamer's well-kept plugins under the LGPL: the common containers, RTP and RTSP,
cameras, PulseAudio, HTTP, adaptive streaming, and FLAC, MP3, VP8 and VP9. Browsers on WebKitGTK,
Rhythmbox, Strawberry, Kamoso and Dino play through them.

## Flags

- `-Dximagesrc=disabled` — no X11 screen capture.
- `-Dqt-method=qmake` — find `qsb`, `moc` and the other Qt tools where `qmake6` says.
- `-Dqt-x11=disabled`, `-Dqt-egl=disabled` — they need GLX and EGLFS, which
  [gst-plugins-base](#port-gst-plugins-base) and [qt6-qtbase](#port-qt6-qtbase) are built without.
- `-Dorc-compiler=disabled` — use the generated C files in the source.
- `-Dhls-crypto=openssl` — otherwise the library found first is used.
- `-Doss=disabled`, `-Doss4=disabled`, `-Djack=disabled` — audio goes through the PulseAudio
  elements; see [Audio](../../../../docs/kdos/03-architecture/session.md#audio).
- `-Dlibcaca=disabled`, and shout2, dv, dv1394 and the AMR codecs — pinned off, whatever is
  installed.

## Notes

- [libsoup3](#port-libsoup3) is loaded at run time, so the build does not miss it. Without it the
  HTTP source and the streaming demuxers register no element. Keep it in `depends`.
- [kamoso](#port-kamoso) shows no camera picture without `-Dqt6=enabled`.
- `build.sh` stops when the taglib, speex, gdkpixbuf or gtk plugin is missing from the package.
