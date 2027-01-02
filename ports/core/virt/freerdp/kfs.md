## About

FreeRDP implements Microsoft's Remote Desktop Protocol. [remmina](#port-remmina) uses its client
library, and [krdp](#port-krdp) shares a Plasma desktop with its server library. The one program is
`sdl-freerdp`, a Wayland window on SDL 3.

## Flags

- `-DWITH_SHADOW=OFF`, `-DWITH_PROXY=OFF` — no server programs.
- `-DWITH_CLIENT_SDL2=OFF` — otherwise built too, because sdl2-compat is installed.
- `-DWITH_SDL_IMAGE_DIALOGS=ON` — pictures in the client's dialogs; off by default.
- `-DCMAKE_DISABLE_FIND_PACKAGE_X11=ON` — link no X library anywhere.
- `-DWITH_WAYLAND=OFF` — upstream's own Wayland client needs deprecated interfaces; the SDL one
  replaces it.
- `-DWITH_DSP_FFMPEG=OFF` — encode sound with FreeRDP's own code.
- `-DWINPR_UTILS_IMAGE_JPEG=ON`, and PNG and WebP — copy pictures between the two machines; off by
  default.
- `-DWITH_OPENH264=OFF` — FFmpeg decodes H.264.
- `-DWITH_FDK_AAC=ON`, `-DWITH_OPUS=ON`, `-DWITH_SOXR=ON` — codecs for the sound.
- `-DWITH_AOM=OFF`, `-DWITH_GSM=OFF`, and those beside them — codecs left out.
- `-DWITH_JSONC_REQUIRED=ON` — otherwise the first of three JSON libraries found is used.
- `-DWITH_RDPECAM_GSTREAMER=OFF` — the camera goes through Video4Linux.
- `-DUSE_VERSION_FROM_GIT_TAG=OFF` — the source is a tarball.

## Notes

- Keep `-DWITH_SERVER=ON`. krdp's configure stops without the server library.
- Keep `-DWITH_BINARY_VERSIONING=OFF`, or the program is called `sdl-freerdp3`.
