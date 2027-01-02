## About

[Audacious]{.idx} is a music player built around a playlist. This port has the program, `audtool`,
which controls it from a terminal, and its libraries. The window, the decoders and the sound output
are all in [audacious-plugins](#port-audacious-plugins): without that port it opens no window and
plays nothing.

## Flags

- `-Dgtk=false` — Builds no GTK support library; the interface is the Qt one.
- `-Dlibarchive=true` — Reads music inside an archive.
- `-Dbuildstamp=KDOS` — Upstream prints `unknown build` after the version.
