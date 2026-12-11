## About
libcdio is a library that gives programs one interface to CD-ROM drives and CD images. It reads
audio CD tracks and the table of contents. Its `libiso9660` part reads ISO 9660 file systems, and
its `libudf` part reads UDF ones; both are file systems used on data discs.

In KDOS, audio CD playback in [mpv](#port-mpv), [mpd](#port-mpd),
[gst-plugins-ugly](#port-gst-plugins-ugly) and [kodi](#port-kodi) goes through it, and
[libcdio-paranoia](#port-libcdio-paranoia) builds its error-correcting ripper on it. The package
also installs the programs `cd-info`, `cd-read`, `cd-drive`, `iso-info`, `iso-read`,
`cdda-player` and `mmc-tool`.

## Flags
- `--disable-cddb` — Build `cd-info` and `cdda-player` without CDDB lookups, which fetch a disc's
  track titles from an online database. configure takes them only from libcddb, which the tree
  has no port for. Without the switch it would warn and leave them out.
- `--disable-vcd-info` — Build `cd-info` without Video CD details, which come from libvcdinfo;
  the tree has no port for it. It is the default.
- `--enable-cxx` — Build the C++ bindings, `libcdio++` and `libiso9660++`, which let C++ programs
  use the library. It is the default.
- `--disable-example-progs` — Build none of the C sample programs under `example/`, and with
  `--disable-cpp-progs` none of the C++ ones.

## Notes
The manual pages of `cd-drive`, `cd-info`, `cd-read`, `iso-info` and `iso-read` are made by
running each freshly built tool through [help2man](#port-help2man), which turns a program's
`--help` text into a manual page. The make rule depends on the program, so the copies in the
tarball are always out of date and are rebuilt. That is why `help2man` is in `depends`.

[ncurses](#port-ncurses) is in `depends` for `cdda-player`'s screen.
