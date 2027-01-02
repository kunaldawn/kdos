## About
Reads the tables that describe a digital television stream. Without it [VLC](#port-vlc) plays no `.ts` or
`.m2ts` file and no DVB stream.

## Flags
- `--enable-release` — Without it configure adds `-DDVBPSI_DIST`, which only the examples read.

## Patches
- `dr_7c-realloc.patch` — Makes the AAC descriptor decoder check the length first and keep the pointer `realloc` returns. Also corrects a shift in the TOT generator.
