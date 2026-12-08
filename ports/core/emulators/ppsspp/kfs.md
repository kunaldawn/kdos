## About

PPSSPP is an emulator for the PlayStation Portable (PSP): a program that runs PSP games on a PC.

The port builds PPSSPP's SDL front end, `PPSSPPSDL`, on [sdl2-compat](#port-sdl2-compat). SDL is a
library that gives a program its window, input and sound. The emulator draws either with desktop
OpenGL through libglvnd, or with Vulkan presented through the Wayland WSI, the part of Vulkan
that puts its pictures into a Wayland window. PPSSPP draws its own interface inside the game
window, so it links no toolkit (a library of ready-made buttons and menus, such as Qt or GTK).

## Flags

- `-DUSING_QT_UI=OFF` — Builds the SDL front end. Upstream, the project that writes PPSSPP, also
  has a Qt wrapper around it, which this turns off.
- `-DUSING_GLES2=OFF` — With `-DUSING_EGL=OFF` and `-DUSING_FBDEV=OFF`, selects desktop OpenGL,
  with SDL making the GL context. The alternatives are OpenGL ES on EGL or on a framebuffer
  device, as embedded boards use.
- `-DUSING_X11_VULKAN=OFF` — Builds no Xlib surface for Vulkan; upstream's default is on.
  [sdl2-compat](#port-sdl2-compat) is built with `-DSDL2COMPAT_X11=OFF`, so there is no X11
  window to hand to such a surface.
- `-DUSE_WAYLAND_WSI=ON` — Vulkan presents through its Wayland surface. This is upstream's
  default, named so that the recipe states it.
- `-DUSE_VULKAN_DISPLAY_KHR=OFF` — Leaves out the Vulkan path that takes over a whole display
  directly, outside any compositor (the program that puts windows on the screen).
- `-DUSE_FFMPEG=ON` — With `-DUSE_SYSTEM_FFMPEG=ON`, builds the decoding behind the PSP's video
  playback (`MediaEngine`) and takes it from the [ffmpeg](#port-ffmpeg) port. Without
  `USE_SYSTEM_FFMPEG`, upstream links the libraries under its `ffmpeg/<platform>/lib`. Its own
  scripts in `ffmpeg/` build those from an FFmpeg copy in the archive, and the release archive
  leaves the directory empty.
- `-DUSE_SYSTEM_LIBSDL2=ON` — With `-DUSE_SYSTEM_LIBPNG=ON`, `-DUSE_SYSTEM_LIBZIP=ON`,
  `-DUSE_SYSTEM_ZSTD=ON`, `-DUSE_SYSTEM_RAPIDJSON=ON` and `-DUSE_SYSTEM_FREETYPE=ON`, links the
  tree's SDL, libpng, libzip, zstd, RapidJSON and FreeType. All but SDL have a copy under `ext/`
  that is compiled when its flag is off. The system SDL is upstream's default everywhere but
  macOS, and is named here.
- `-DUSE_MINIUPNPC=ON` — With `-DUSE_SYSTEM_MINIUPNPC=ON`, builds UPnP port forwarding for ad hoc
  network play, through the [miniupnpc](#port-miniupnpc) port. PPSSPP uses it only when the user
  turns it on.
- `-DUSE_SYSTEM_SNAPPY=OFF` — With `-DUSE_SYSTEM_LIBCHDR=OFF`, compiles snappy and libchdr from
  the copies in `ext/`. libchdr reads CHD disc images, and it is not a KDOS port.
- `-DUSE_DISCORD=OFF` — Leaves out Discord rich presence, which upstream builds by default from
  `ext/discord-rpc`.
- `-DUSE_CCACHE=OFF` — Stops the build wrapping the compiler in ccache when it finds one.
- `-DHEADLESS=OFF` — With `-DUNITTEST=OFF` and `-DATLAS_TOOL=OFF`, builds none of the developer
  targets: the `PPSSPPHeadless` test runner, the unit tests, and the tool that generates the font
  atlases.
- `-DGOLD=OFF` — Upstream's default, named. `GOLD` builds the paid "PPSSPP Gold" edition, whose
  binary is `PPSSPPGold`. With it off the binary is `PPSSPPSDL`, the name the desktop entry runs.

## Patches

- `no-version-check.patch` — Removes Linux from the platforms for which `Config::SupportsUpgradeCheck()` is true. Without the patch, PPSSPP fetches `http://www.ppsspp.org/version.json` on every fifth start for as long as its "check for new version" setting, which is on by default, stays on.

## Notes

`test ! -e "$PKG/usr/include"` stops the build if the install puts anything under `/usr/include`.
That way no header of a library compiled from `ext/` can reach the package beside the program.

`build.sh` deletes every interface translation in `/usr/share/ppsspp/assets/lang` except
`en_US.ini`. These `.ini` files are not message catalogs, so the package-wide English-only rule
does not reach them on its own; see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).
PPSSPP falls back to `en_US` for every string.

`build.sh` replaces upstream's desktop entry, the file that puts a program in the application
menu, for two reasons:

- Upstream's `StartupWMClass` names an identifier the SDL front end never sets. SDL's Wayland
  app_id, the name a window reports to the desktop, is the executable's name.
- Upstream's `MimeType` claims every CD image and every ZIP file. This entry claims only
  `application/x-compressed-iso`, which upstream's `assets/mime/ppsspp.xml` defines.
