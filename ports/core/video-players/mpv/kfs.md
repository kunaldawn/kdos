## About

mpv plays video from a command line or by opening a file. `libmpv` is its engine for other players,
such as [haruna](#port-haruna).

## Flags

- `-Dbuild-date=false` — Two builds would otherwise differ.
- `-Dx11=enabled`, `-Degl-x11=enabled` — [smplayer](#port-smplayer) embeds mpv by X11 window, and
  has sound but no picture without them.
- `-Dvaapi-x11=disabled` — [libva](#port-libva) is built without X11.
- `-Dcplugins=enabled` — Load C plugins, such as [mpv-mpris](#port-mpv-mpris).
- `-Dlua=luajit` — The controls are Lua scripts, and mpv takes only Lua 5.1 or 5.2.
- `-Dsixel=enabled` — Show video in a terminal.
- `-Duchardet=enabled` — Read subtitles in old character sets.
- `-Dpulse=disabled` — PipeWire has an output of its own.
- `-Dshaderc=disabled` — [libplacebo](#port-libplacebo) compiles shaders with glslang.

## Notes

- **Every optional part is named on or off.** One left at `auto` depends on what the build tree
  holds, so name each new one.
- **`gpu-sw=yes` in `/etc/mpv/mpv.conf`** must stay. Without it mpv refuses software rendering,
  tries X11 instead and stops on an assertion, so in a virtual machine it never opens.
- **[yt-dlp](#port-yt-dlp)** is in `depends` for web addresses, at run time.
