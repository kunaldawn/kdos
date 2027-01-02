## About

[Rhythmbox]{.idx} is GNOME's music player, with audio CDs, phones and portable players, internet
radio and podcasts. It plays through [gstreamer](#port-gstreamer), and AAC files through
[gst-libav](#port-gst-libav).

## Flags

- `-Ddaap=disabled`, `-Dgrilo=disabled` — libdmapsharing and Grilo are not ports.
- `-Dbrasero=enabled` — Writes a playlist to a CD. This and the other features set to `enabled` are
  `auto` upstream, and drop out in silence.

## Notes

The online plugins have no build switch. They send nothing until you sign in to an account.

Upstream has the icon as SVG only, so `build.sh` draws the PNG sizes.
