## About

[cmus]{.idx} is a music player for the terminal, driven from the keyboard, with a library, playlists
and a queue.

## Flags

- `CONFIG_ALSA=y` — The one output. ALSA's default device goes to PipeWire.
- `CONFIG_PULSE=n` — cmus would prefer it to ALSA, as a second way to the same server.
- `CONFIG_FFMPEG=y` — Plays what no other plugin does, such as `.m4a` and `.wma`.
- `CONFIG_MPRIS=y` — Lets the panel and the media keys control it, through [basu](#port-basu). The
  patch makes the configure take basu and not libelogind.
- `CONFIG_MP4=n` — Needs mp4v2, which is not a port.
- `CONFIG_CDDB=n` — Needs libcddb, which is not a port, so a CD shows numbered tracks.

## Notes

Name every plugin `y` or `n`. Left out, one is built whenever its library happens to be there; with
`y`, a missing library stops the configure.
