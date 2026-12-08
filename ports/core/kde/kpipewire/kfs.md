## About

KPipeWire is the library Plasma uses to show or record a live picture of the screen or of a
window. It is Plasma's screen-cast client for PipeWire, the multimedia server that carries audio
and video streams between programs.

It takes the video stream a compositor, the program that draws every window on the screen, offers
through the screen-cast portal or KWin's own screen-cast protocol. It imports the stream's frames
as DMA-BUF textures, which are images in graphics memory shared without being copied. It then
does one of three things:

- show the frames in Qt Quick (`org.kde.pipewire`);
- encode them to a file (`org.kde.pipewire.record`);
- watch which streams are open (`org.kde.pipewire.monitor`).

Spectacle records with it, the task manager's window thumbnails are drawn with it, and
[krdp](#port-krdp) and krfb send the desktop over the network through it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations of its messages. The
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The configure, the step where CMake checks what the build needs, requires every dependency and
has no switch to leave one out:

- PipeWire;
- FFmpeg's `libavcodec`, `libavformat`, `libavfilter`, `libavutil` and `libswscale`;
- GBM from [mesa](#port-mesa);
- EGL through [libglvnd](#port-libglvnd);
- [libepoxy](#port-libepoxy), [libdrm](#port-libdrm) and [libva](#port-libva).

The recorder asks FFmpeg for its encoders by name when a recording starts. What it can write is
therefore decided by the [ffmpeg](#port-ffmpeg) port and not here. `libx264`, `libvpx` and
`libvpx-vp9`, `libwebp`, `gif` and the VA-API `h264_vaapi` are built there. The `libopenh264`
encoder is not, and the recorder skips it.
