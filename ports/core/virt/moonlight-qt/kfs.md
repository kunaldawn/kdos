## About

Moonlight shows and controls a game that runs on another computer, over the network. That
computer runs Sunshine, or NVIDIA's discontinued GameStream host. Moonlight decodes the video
through [ffmpeg](#port-ffmpeg) on the graphics card, by VA-API or Vulkan, and draws it with
[libplacebo](#port-libplacebo) or EGL.

## Flags

- `CONFIG+=disable-libvdpau` — No VDPAU, the X11-only video decoding interface.
- `CONFIG+=disable-mmal` — No decoder for the first Raspberry Pi boards.
- `CONFIG-=force_debug_info` — The project turns on `-g` for every build. Without this the
  program carries about 30 MB of debug information.

## Notes

The release archive has no top directory. The builder strips the first path component of every
archive, which here would mix the source directories together, so `build.sh` unpacks it a second
time into `tree/` and builds there. The archive carries upstream's submodules.

`no-mapping-download.patch` removes a request to moonlight-stream.org on every start, for a newer
list of game controllers. The list in the source is compiled in and is the one used, so a
controller newer than the package may have no mapping.

The project reads `CFLAGS`, `CXXFLAGS` and `LDFLAGS` from the environment and adds them to
qmake's own.
