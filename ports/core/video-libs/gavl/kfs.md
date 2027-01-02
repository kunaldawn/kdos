## About
Converts video frames and audio samples between formats. [frei0r-plugins](#port-frei0r-plugins) uses it.

## Flags
- `--with-cpuflags=none` — The default compiles for the processor of the build machine.
- `LDFLAGS="$LDFLAGS"` — configure replaces the tree's link flags. This puts them back; without it the link loses
  `-z now`.

## Patches
- `no-x87-fpmath.patch` — Stops configure from adding `-mfpmath=387`, which compiles the arithmetic for the x87 unit and not SSE.

## Notes
Only `gavl` and `include` are built. The test programs in `src` call `memset` without its header, which GCC 14
and later refuse.
