## About
Reads the titles and chapters of a DVD-Video disc. [libdvdnav](#port-libdvdnav), [ffmpeg](#port-ffmpeg),
[VLC](#port-vlc) and [mpv](#port-mpv) use it.

## Flags
- `-Dlibdvdcss=enabled` — Link [libdvdcss](#port-libdvdcss). At `auto`, a build without it still succeeds, and a
  scrambled disc is then read without being decrypted.

## Patches
- `musl-off64_t.patch` — Declares `off64_t` in `dvd_filesystem.h` on musl. Without it, a program that includes `sys/types.h` first does not compile, libdvdnav and mpv among them.
