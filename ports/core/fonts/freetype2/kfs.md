## About
FreeType is the library that turns a font file into the shapes you see on screen. It reads font
files (TrueType, OpenType, Type 1, CFF, WOFF and WOFF2, PCF and BDF bitmap fonts and more) and
renders their glyphs, the individual character shapes, into bitmaps. It also applies hinting,
which adjusts a glyph's outline to the pixel grid.

Nearly every program that draws text on KDOS reaches FreeType, usually through
[fontconfig](#port-fontconfig), cairo, [harfbuzz](#port-harfbuzz) or Qt, which renders the whole
Plasma desktop's text with it.

## Flags
- `--enable-freetype-config` — Installs the `freetype-config` script, which prints the compiler
  and linker flags for FreeType as `pkg-config freetype2` does. Upstream leaves it off by default.
  With it on, a build system that asks the script rather than pkg-config still finds the library.
- `--with-zlib=yes` — Decompresses gzip-compressed fonts (such as `.pcf.gz`) with the system
  [zlib](#port-zlib) rather than the copy FreeType carries. Because the flag is named `yes`, a
  missing library is a configure error instead of a silent fallback.
- `--with-bzip2=yes` — Reads bzip2-compressed fonts (`.pcf.bz2`), through [bzip2](#port-bzip2).
  The library is required, as above.
- `--with-png=yes` — Decodes the PNG glyph images of colour bitmap fonts (`CBDT` and `sbix`
  tables, as in [noto-emoji](#port-noto-emoji)), through [libpng](#port-libpng). Without it those
  glyphs do not render.
- `--with-brotli=yes` — Decompresses WOFF2 fonts, which are Brotli-compressed, through
  [brotli](#port-brotli).
- `--with-harfbuzz=dynamic` — Lets the autohinter use HarfBuzz without linking it. The
  autohinter is the FreeType module that hints a glyph from its outline alone, without the font's
  own hinting instructions. It uses HarfBuzz to find the glyphs that OpenType features reach
  (small capitals, ligatures, alternates) and hint them like their base letters. With `dynamic`,
  FreeType does not link `libharfbuzz`; it calls `dlopen("libharfbuzz.so.0")` at run time to load
  the library, and does without it when the library is absent. HarfBuzz is built against FreeType,
  so linking it here would be a dependency cycle.
- `--with-librsvg=no` — Does not look for librsvg. Upstream uses it only to render OpenType SVG
  glyphs in FreeType's demo programs, which this port does not build, so the library is the same
  either way.

## Notes
HarfBuzz is reached only through `dlopen`, so `readelf -d /usr/lib/libfreetype.so`, which prints
a file's dynamic section with the libraries it is linked against, does not list it, and no
dependency records it. The autohinter's OpenType support is there exactly when the
[harfbuzz](#port-harfbuzz) package is installed. When `libharfbuzz.so.0` cannot be loaded,
FreeType falls back to hinting without it, with no error.
