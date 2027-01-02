## About

[DSDA-Doom]{.idx} is a Doom engine for speedrunners, from the PrBoom+ line. It records and plays
back demos exactly, and supports the Boom, MBF and MBF21 extensions. [freedoom](#port-freedoom)
gives it a free game to play.

## Flags

- `-DENABLE_PACKAGING=OFF` — leave out upstream's own packaging targets.
- `-DSTRICT_FIND=ON` — stop when an optional library is missing; otherwise a music or image format
  would be dropped silently.
- `-S prboom2` — the CMake project is in this directory, not at the top.

## Notes

`build.sh` writes its own desktop entry, with the app id in `StartupWMClass`. It keeps upstream's
`MimeType=application/x-doom-wad`, so that a WAD file opens in the game.
