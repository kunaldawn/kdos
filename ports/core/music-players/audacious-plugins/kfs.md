## About

audacious-plugins holds the window, decoders, outputs and effects of [audacious](#port-audacious).
Without it that player opens no window and plays nothing.

## Flags

- `-Dgtk=false` — Must match the audacious port, which builds no GTK library.
- `-Dskins=true` — The Winamp-skinned interface, beside the Qt one.
- `-Dpipewire=true` — The output; `-Dalsa=true` is the fallback. The others reach the same sound
  server.
- `-Dscrobbler2=false` — This, `-Dlyrics=false`, `-Dstreamtuner=false`, `-Dampache=false`,
  `-Dcdaudio-cddb=false`, `-Dneon=false` and `-Dmms=false` leave out what works only online.
- `-Dhotkey=false` — It grabs keys on an X server, and a Wayland session gives it none.

## Notes

A plugin set to `true` still drops out when its library is missing, with only a line in meson's
summary. Read that summary after a bump or a change to `depends`.

The SID plugin needs [libsidplayfp](#port-libsidplayfp) built against
[libresidfp](#port-libresidfp).
