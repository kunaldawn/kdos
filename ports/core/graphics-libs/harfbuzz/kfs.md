## About

HarfBuzz shapes text: given Unicode text and a font, it chooses the glyphs and their positions.
pango, Qt, LibreOffice, Chromium, libass and SDL_ttf use it.

## Flags

- `-frandom-seed=harfbuzz`, `-D b_lto=true` — link-time optimisation with repeatable section names;
  see [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-D graphite2=enabled` — shape fonts with SIL Graphite tables; off by default.
- `-D icu=enabled` — build `libharfbuzz-icu`, which WebKitGTK requires.
- `-D gpu_demo=disabled` — the demo needs GLEW and GLFW from the same phase, so on `auto` the result
  would depend on the build order.
- `-D benchmark=disabled` — build no benchmarks.

## Notes

- Keep `-D chafa=disabled`. chafa needs librsvg, which needs harfbuzz, so linking it is a cycle.
- pango's introspection data includes HarfBuzz's, so pango does not build without
  `-D introspection=enabled` here.
