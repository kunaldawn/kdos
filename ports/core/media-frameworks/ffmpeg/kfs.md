## About

FFmpeg records, converts and streams audio and video: the `ffmpeg` and `ffprobe` programs, and the
`libav*` libraries that mpv, GStreamer, PipeWire, OBS Studio and Blender use. What you can do with
it is in
[Media, colour and time](../../../../docs/kdos/02-user-guide/administration.md#media-colour-and-time).

## Flags

- `-frandom-seed=ffmpeg`, `--enable-lto=auto` — link-time optimisation with repeatable section
  names; see [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `--disable-stripping` — leave the symbols to kpkg.
- `--enable-gpl`, `--enable-version3` — needed by x264, x265, rubberband, vid.stab and the DVD
  libraries; the package is GPL-3.0-or-later, and `LICENSE.notice` lists every component.
- `--enable-opencl` — the filters need a driver named in `RUSTICL_ENABLE`, set in
  `/etc/profile.d/50-opencl.sh`.
- `--disable-libxcb`, `--disable-xlib` — no X11 capture or output.
- `--disable-vdpau`, `--disable-sndio`, `--disable-ffnvcodec`, `--disable-cuda-llvm`,
  `--disable-amf` — not ports.

## Notes

- configure turns on many libraries by itself when it finds them. Name each one on or off, or the
  package depends on what was installed first.
- Keep `--disable-sdl2`. sdl2-compat reaches FFmpeg through sdl3 and pipewire, so it would be a
  cycle. That is why there is no `ffplay`.
- Do not enable libjack: it is PipeWire's, and pipewire links FFmpeg.
- When `--glslc=glslang` does not work, configure only drops the Vulkan filters and encoders.
  `build.sh` checks for them and stops.
- Whatever links FFmpeg takes on its GPL.
