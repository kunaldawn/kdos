## About

fastfetch prints a summary of the system. On KDOS it also gives the login banner its information
column;
[`kdos-banner`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-banner-and-kdos-getty) puts
the logo beside it.

## Flags

- `-DENABLE_XCB_RANDR=OFF`, `-DENABLE_XRANDR=OFF`, `-DENABLE_VAX11=OFF`, `-DENABLE_GLX=OFF` — Use no
  X library; Wayland, DRM and EGL answer instead.
- `-DENABLE_WAYLAND=ON` — A missing library gives only a message and drops its feature, for this and
  every other switch that is on. Keep each library in `depends`.
- `-DLUA_INCLUDE_DIR=/usr/include/lua5.4`, `-DLUA_LIBRARY=/usr/lib/liblua5.4.so` — fastfetch opens
  `liblua5.<minor>.so` by name, and only [lua54](#port-lua54) has such a file.

## Notes

**The layout is in two files.** `config.jsonc` here becomes `/etc/xdg/fastfetch/config.jsonc`. New
accounts get their own copy from `fs/etc/skel`, and that one wins. Change both.
