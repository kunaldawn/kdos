## About
PPSSPP emulates the PlayStation Portable. This is its SDL program, `PPSSPPSDL`, on
[sdl2-compat](#port-sdl2-compat), drawn with OpenGL or with Vulkan on Wayland.

## Flags
- `-DUSING_X11_VULKAN=OFF` — Upstream's default is on, and [sdl2-compat](#port-sdl2-compat) gives no
  X11 window.
- `-DUSE_VULKAN_DISPLAY_KHR=OFF` — Leave out drawing to a whole display without a compositor.
- `-DUSE_SYSTEM_FFMPEG=ON` — Link the [ffmpeg](#port-ffmpeg) port. Without it, upstream wants
  libraries that the archive does not carry.
- `-DUSE_SYSTEM_LIBPNG=ON`, `-DUSE_SYSTEM_LIBZIP=ON`, `-DUSE_SYSTEM_ZSTD=ON`,
  `-DUSE_SYSTEM_RAPIDJSON=ON`, `-DUSE_SYSTEM_FREETYPE=ON`, `-DUSE_SYSTEM_MINIUPNPC=ON` — Use the
  ports, not the copies in `ext/`.
- `-DUSE_SYSTEM_SNAPPY=OFF`, `-DUSE_SYSTEM_LIBCHDR=OFF` — Use the copies in `ext/`; libchdr is not a
  port.
- `-DUSE_DISCORD=OFF` — Do not tell Discord which game is running.

## Patches
- `no-version-check.patch` — Stops the check for a new version, which asks ppsspp.org on every fifth
  start.

## Notes
The build stops if the install puts anything in `/usr/include`. That would be the headers of a
library from `ext/`.

`build.sh` deletes the translations itself, because they are `.ini` files and kpkg removes only
message catalogues.

Keep KDOS's desktop entry. Upstream's `StartupWMClass` matches no window, and its `MimeType` claims
every CD image and ZIP file.
