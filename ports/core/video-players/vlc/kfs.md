## About

[VLC]{.idx} plays files, discs and streams, and converts them. [calligra](#port-calligra) also needs
it for sound, through [phonon-backend-vlc](#port-phonon-backend-vlc). Its Qt 5 window runs under
Xwayland.

## Flags

- `LUA_CFLAGS` — With `LUA_LIBS` and `LUAC`: use [lua54](#port-lua54). The tree's `lua` is too new.
- `BUILDCC` — configure looks for `c11-gcc` or `c99`, and stops without one.
- `--enable-lirc` — A missing library drops this, `--enable-png` and `--enable-jpeg` without a word,
  and `--enable-libass` and others with a warning. Keep each in `depends`.
- `--enable-merge-ffmpeg` — One plugin for all of FFmpeg.
- `--disable-libplacebo` — VLC 3 needs a version before 6.
- `--disable-postproc` — The [ffmpeg](#port-ffmpeg) port has no libpostproc.
- `--disable-opencv`, `--disable-freerdp`, `--disable-sid`, `--disable-sdl-image` — VLC 3 wants
  older versions than the ports.
- `--disable-fdkaac` — Its licence does not go with the GPL.

## Patches

- `fribidi_allow_deprecated.patch` — Lets the text renderer use FriBidi's old functions.
- `musl-ioctl.patch` — Gives `v4l2_ioctl` the type of musl's `ioctl()`.

## Notes

- **`plugins.dat` is deleted,** because packaging resets the times it records. kpkg writes it again
  with `vlc-cache-gen`. Without it libvlc loads every plugin, Qt 5 among them, and a Qt 6 program
  such as [kasts](#port-kasts) crashes.
- **The entry claims no file types;** `kde-mimeapps.list` puts VLC behind Haruna.
- **The privacy question** is answered in `/etc/skel/.config/vlc/vlcrc`.
