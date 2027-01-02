## About

Moonlight shows and controls a game that runs on another computer with Sunshine or NVIDIA's
GameStream. It decodes the video on the graphics card, through [ffmpeg](#port-ffmpeg).

## Flags

- `CONFIG+=disable-libvdpau` — no VDPAU, which is X11 only.
- `CONFIG+=disable-mmal` — no decoder for old Raspberry Pi boards.
- `CONFIG-=force_debug_info` — otherwise the project adds `-g`, about 30 MB of debug information.

## Notes

- The archive has no top directory, and the builder strips one. So `build.sh` unpacks it again, into
  `tree/`, and builds there.
- The patch stops a download of controller mappings at every start. A controller newer than the
  package may have no mapping.
