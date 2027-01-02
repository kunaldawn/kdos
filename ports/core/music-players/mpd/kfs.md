## About

mpd plays music in the background, under the control of a client such as [rmpc](#port-rmpc). The
package has no configuration file: the user service `25_mpd.sh` starts mpd once an `mpd.conf`
exists. The media keys reach it through
[`kdos-mpctl mpris`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-mpctl).

## Flags

- `--wrap-mode=nofallback` — A missing library stops the configure; meson would otherwise build a
  bundled one.
- `-Dpulse=disabled` — The PipeWire plugin reaches the same server.
- `-Djack=enabled` — Builds against the JACK library of [pipewire](#port-pipewire).
- `-Dhttpd=false`, `-Dsnapcast=false` — mpd opens no network listener to stream from.
- `-Dffmpeg=enabled` — Plays AAC, WavPack and Musepack too, so their own decoders are off.
- `-Dsmbclient=disabled` — Upstream warns that libsmbclient crashes mpd.
- `-Dhtml_manual=false` — Builds the manual pages alone.

## Notes

Name every feature option. One left out is `auto`, and its plugin is then built only when the
library happens to be there. Of the options that are off, some need a library that is a port but not
in `depends`: add it there to turn one on.

MIDI files play through `/usr/share/sounds/sf2/FluidR3_GM.sf2`, which
[fluidr3-gm-sf3](#port-fluidr3-gm-sf3) provides.

Without a `log_file` line in `mpd.conf`, mpd logs nothing once it has started.
