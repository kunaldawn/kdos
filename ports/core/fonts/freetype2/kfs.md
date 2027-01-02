## About

FreeType reads font files and draws their glyphs. Nearly every program that shows text uses it.

## Flags

- `--enable-freetype-config` — the old `freetype-config` script, for builds that do not ask pkg-config.
- `--with-bzip2=yes`, `--with-brotli=yes` — compressed bitmap fonts, and WOFF2; `yes` makes a missing library an error.
- `--with-harfbuzz=dynamic` — loads HarfBuzz at run time; HarfBuzz is built against FreeType, so linking it would be a cycle.
- `--with-librsvg=no` — only FreeType's demo programs use it.

## Notes

- Without `--with-png=yes`, colour emoji do not draw.
- No dependency records HarfBuzz. If `libharfbuzz.so.0` is missing, FreeType hints without it and
  reports nothing.
