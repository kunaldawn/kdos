## About

Dragon Media Backend plays audio for KDE's music players: files, CDs and internet radio, through
[ffmpeg](#port-ffmpeg). [Elisa](#port-elisa) plays through it.

## Notes

Keep [pipewire](#port-pipewire), [libpulse](#port-libpulse) and [libcdio](#port-libcdio) in
`depends`. Each part has no switch and drops out in silence when its library is missing.

KDE publishes the 0.90 series under `unstable/` on its download server.
