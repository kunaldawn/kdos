## About

Chinese input through Rime schemas for [fcitx5](#port-fcitx5), over [librime](#port-librime) and
[rime-data](#port-rime-data). It is in no group, so you install it by name.

## Flags

- `-D RIME_DATA_DIR=/usr/share/rime-data` — Left out, upstream takes whichever of four directories
  exists in the build root.

## Notes

The engine names the oldest fcitx5 it accepts, so update that port first.
