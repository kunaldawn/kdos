## About

Terminus as a scalable font, for programs that draw text with Pango, which has no bitmap fonts. It is
built from the same sources as [terminus-font](#port-terminus-font), and named `Terminus (TTF)` to
keep the two apart.

## Flags

- `-f 'Terminus (TTF)'`, `-e AX86` — the family name and vendor code that upstream's script sets.
- `-C` — the copyright line, with its year from `SOURCE_DATE_EPOCH`.
- `-A ' -a 0'` — tells potrace to keep every corner sharp.
- `-V "$version"` — mkttf's release number, which is not Terminus's own, `_terminus`.
- `-O` — sets the bold and italic bits, which newer FontForge releases leave to the script.

## Notes

- `build.sh` repeats the steps of upstream's `mkttf.sh`, which writes the clock's year into each face.
  Compare the two on a bump.
- mkttf enlarges each glyph with `magick` before tracing it, so [imagemagick](#port-imagemagick) is in
  `depends`.
