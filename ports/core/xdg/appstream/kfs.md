## About
Reads and writes the descriptions of applications that [Discover](#port-discover) shows.
[kdos-discover](#port-kdos-discover) writes the catalogue of the installed ports with it.

## Flags
- `-Dqt=true` — The Qt library Discover needs. It puts this port in `43_toolkits`.
- `-Dcompose=true` — The command that makes a catalogue.
- `-Dblake3-support=false` — BLAKE3 is not a port.
- `-Ddisplay-detection=wayland` — Never ask X11 for the screen size.

## Notes
- The archive has one directory too many, so `build.sh` enters `AppStream-$version` first.
- [libvips](#port-libvips) must be built no later than this port's phase.
