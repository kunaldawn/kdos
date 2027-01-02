## About

GEGL is the image processing engine under [gimp](#port-gimp): filters and tools are graphs of its
operations, in the pixel formats of [babl](#port-babl). The `gegl` command runs such a graph.

## Flags

- `-Dvapigen=enabled` — build the Vala bindings.
- `-Dgdk-pixbuf=enabled`, and the other image libraries — named, so that a missing one stops the
  build instead of leaving a format out.
- `-Dlibspiro=enabled` — Spiro curves in the `gegl` command.
- `-Dumfpack=enabled` — the `matting-levin` operation, which GIMP's foreground select offers.
- `-Dlibav=disabled` — no video operations; with them every [ffmpeg](#port-ffmpeg) bump would
  rebuild this port.
- `-Dsdl1=disabled`, and lua, mrg, sdl2 and sdl3 — no viewer window.
- `-Dmaxflow=disabled` — maxflow is not a port.
- `-Djasper=disabled`, `-Dlibv4l=disabled`, `-Dlibv4l2=disabled` — no JPEG 2000 loader and no video
  capture.

## Notes

- poly2tri-c is not a port and is built from the copy under `subprojects/`. `--wrap-mode=nodownload`
  allows that; `nofallback` would not.
- `build.sh` fails when `matting-levin.so` or the link to libspiro is missing from the package.
