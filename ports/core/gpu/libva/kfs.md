## About

libva loads the driver that decodes and encodes video on the graphics card. ffmpeg, mpv, VLC and the
browsers use it.

## Flags

- `-Dwith_wayland=yes` — named, because the default only probes for Wayland.
- `-Dwith_x11=no`, `-Dwith_glx=no` — nothing here needs the X11 display, and the default would build it or not by what is installed.

## Notes

- When no driver loads, ffmpeg and mpv decode on the processor and say nothing. `vainfo`, from
  [libva-utils](#port-libva-utils), shows what loaded.
