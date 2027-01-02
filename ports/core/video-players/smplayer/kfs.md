## About

[SMPlayer]{.idx} puts windows and menus around [mpv](#port-mpv) and remembers where each file
stopped. mpv draws into its window by X11 number, so it runs under Xwayland.

## Flags

- `QMAKE=qmake-qt5` — The code does not build with Qt 6.
- `DEFINES+=NO_MPLAYER` — MPlayer is not a port.
- `QMAKE_CFLAGS_RELEASE` — With the C++ and linker ones, pass the tree's flags, which qmake does not
  read from the environment.
- `CFLAGS_EXTRA=-Wno-error` — The bundled web server compiles with `-Werror`.

## Patches

- `offline.patch` — Compiles out the update check, the subtitle search, the YouTube code that downloads a `yt-dlp` binary, and Chromecast.

## Notes

- **Unpack the manual page.** The install packs it with gzip, which records the time, and two builds
  then differ.
- **Do not set `DOC_PATH` on the `make` line.** Its quotes are lost there.
- **The entry claims no file types;** `mimeapps.list` chooses the default player.
