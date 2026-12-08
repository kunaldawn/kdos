## About

fastfetch prints a summary of the system beside a logo: the distribution, kernel, uptime, shell,
display, desktop, CPU, GPU, memory, disks and more. On KDOS it also supplies the information
column of the login banner. The banner is drawn by
[`kdos-banner`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-banner-and-kdos-getty),
which takes the column from `fastfetch --logo none` and puts its own logo beside it. The recipe
has a second source, `config.jsonc`, which is the KDOS layout of that column. It is installed as
`/etc/xdg/fastfetch/config.jsonc`.

## Flags

- `-DENABLE_XCB_RANDR=OFF` — and `-DENABLE_XRANDR=OFF`: turn off fastfetch's two probes of an X
  display server. Their source files, `src/detection/displayserver/linux/xcb.c` and `xlib.c`, are
  always compiled, but the code in them sits inside `#ifdef FF_HAVE_XCB_RANDR` and
  `#ifdef FF_HAVE_XRANDR` blocks, and only these switches define those names. With both off, the
  display is reported through the Wayland probe alone and no X library is needed.
- `-DENABLE_VAX11=OFF` — and `-DENABLE_GLX=OFF`: the same for two more X paths. One is libva's
  X11 backend, used to detect video codecs, and the other is GLX, used to detect OpenGL. VA-API,
  the video acceleration interface, is still queried over DRM, the kernel's graphics interface,
  and OpenGL through EGL.
- `-DENABLE_WAYLAND=ON` — and every other `ENABLE_*=ON`: Vulkan, DRM, VA-API over DRM, GIO,
  D-Bus, SQLite, EGL, ImageMagick 7, chafa, zlib, libelf and Lua. These are upstream's defaults on
  Linux. The recipe names them so that it states which libraries the binary is built for. A
  switch does not make its library present: when the library is missing, the build only prints
  `Library: missing: <NAME>` and carries on without it. Each switch turned on therefore has its
  port in `depends`. fastfetch opens almost all of these libraries with `dlopen()`, the call that
  loads a library while the program runs, so the build needs only their headers and pkg-config
  files. Two readings use no library at all: the sound devices are read over PulseAudio's native
  protocol, which PipeWire serves, and a monitor's brightness over DDC/CI on `/dev/i2c-*`.
- `-DLUA_INCLUDE_DIR=/usr/include/lua5.4` — and `-DLUA_LIBRARY=/usr/lib/liblua5.4.so`: build the
  Lua scripting against [lua54](#port-lua54). At run time fastfetch opens Lua by the name
  `liblua5.<minor>.so`, and only lua54 installs a library with such a name. The
  [lua](#port-lua) port names its library `liblua.so`, so scripting built against its headers
  could never load.
- `-DENABLE_VDPAU=OFF` — and `ENABLE_DCONF`, `ENABLE_EET`, `ENABLE_RPM`, `ENABLE_IMAGEMAGICK6`,
  `ENABLE_LIBZFS`, `ENABLE_OPENCL`: off. VDPAU, EET, RPM, ImageMagick 6 and libzfs are not ports.
  [dconf](#port-dconf) and the OpenCL loader [ocl-icd](#port-ocl-icd) are ports, and their
  switches are off all the same, so fastfetch reports no dconf settings and no OpenCL devices.
- `-DENABLE_SYSTEM_YYJSON=OFF` — use the copy of yyjson, a JSON library, that is embedded in
  fastfetch's tree. yyjson is not a port. This is upstream's default.
- `-DBUILD_TESTS=OFF` — build no test programs. This is upstream's default.

## Notes

`config.jsonc` is a source of the recipe and has its own `sha256 =` line, so editing it changes
the recipe and rebuilds the port. The file lays out the information column, both for the login
banner and for a bare `fastfetch`. The banner itself runs fastfetch with `--logo none` and places
the logo beside the output.

The layout lives in two places. fastfetch reads `/etc/xdg/fastfetch/config.jsonc` only when the
user has no `~/.config/fastfetch/config.jsonc`, and `/etc/skel` (`fs/etc/skel` in the source
tree) gives every new account its own copy of the layout. A change to the banner's layout
therefore goes into both files; otherwise new accounts keep the old one.
