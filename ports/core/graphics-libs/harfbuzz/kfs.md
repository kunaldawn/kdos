## About

HarfBuzz is a text shaping engine for OpenType fonts. Shaping is the step between text and
drawing: given a run of Unicode text and a font, HarfBuzz chooses the glyphs (the shapes the font
draws) and their positions. In doing so it applies ligatures, kerning, mark placement and the
rules of complex scripts such as Arabic, Devanagari and Thai.

pango (and through it GTK and the compositor's window titles), Qt, LibreOffice, Chromium, libass,
SDL_ttf and FreeType's autohinter, which loads it at run time, all shape through it. Besides
`libharfbuzz` this build installs `libharfbuzz-icu`, `libharfbuzz-gobject`, `libharfbuzz-cairo`,
the subsetter, the raster, vector and GPU glyph libraries, the `hb-view`, `hb-shape`, `hb-info`,
`hb-subset`, `hb-raster` and `hb-vector` tools, and the introspection data.

## Flags

- `-frandom-seed=harfbuzz` — Fixes the name GCC gives each object's `.gnu.lto_*` sections. Those
  sections exist under link-time optimisation (LTO), where the compiler optimises the library as
  a whole when it links it, and their names are otherwise random on every build. HarfBuzz is one
  of the hot libraries the tree builds with LTO, and every one of them carries the seed in
  `CFLAGS` and, for C++, `CXXFLAGS` (see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port)).
- `-D b_lto=true` — Turns on link-time optimisation, through meson's own switch for it.
- `-D glib=enabled`, `-D gobject=enabled` — Use GLib's Unicode functions as a Unicode backend,
  and build `libharfbuzz-gobject`, the GObject types introspection is generated from.
- `-D freetype=enabled` — Builds the FreeType font functions (`hb-ft`). pango and FreeType's own
  users hand HarfBuzz their faces through them.
- `-D cairo=enabled` — Builds `libharfbuzz-cairo`, which draws shaped text with cairo, and the
  `hb-view` tool built on it.
- `-D png=enabled`, `-D zlib=enabled` — Let the raster glyph library write PNG and the vector one
  compress its output.
- `-D chafa=disabled` — Builds `hb-view` without chafa's terminal output. chafa reaches librsvg,
  which depends on harfbuzz, so linking it here would be a dependency cycle: each port would need
  the other built first.
- `-D graphite2=enabled` — Builds the Graphite shaper, for fonts that carry SIL Graphite tables,
  through [graphite2](#port-graphite2). Upstream's default is off.
- `-D icu=enabled` — Builds `libharfbuzz-icu`, the ICU Unicode functions as a separate module,
  which WebKitGTK requires.
- `-D gpu_demo=disabled` — Builds no `hb-gpu` demo. It needs GLEW, GLFW and GL, which are ports
  built in the same phase, so on `auto` the result would follow build order.
- `-D docs=disabled`, `-D tests=disabled`, `-D benchmark=disabled` — Build no API reference, no
  test suite and no benchmarks.
- `-D introspection=enabled` — Generates `HarfBuzz-0.0.gir` and its typelib, the files that
  describe the library's API to other languages. pango's GIR includes HarfBuzz's, so pango's
  introspection, and every binding built on it, needs this one.
