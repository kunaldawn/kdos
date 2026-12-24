## About

Terminus is a fixed-width font drawn pixel by pixel. Terminus TTF is the same face as a scalable
TrueType font. KDOS builds it for the programs that draw text through Pango, a text layout
library that renders no bitmap fonts.

The port compiles the font from BDF files, a plain-text format for bitmap fonts. They are the same
BDF sources the [terminus-font](#port-terminus-font) port builds the console and bitmap fonts from.
The work is done by upstream's own pipeline, mkttf, in three steps:

- every pixel size goes into one face as a bitmap strike, a ready-drawn set of glyphs for that
  size;
- the largest size is traced into curves with potrace;
- FontForge writes the TrueType file.

The family name is `Terminus (TTF)`, distinct from the bitmap `Terminus`. A program that asks for
`Terminus` by name keeps drawing the bitmap, and only the programs that ask for `Terminus (TTF)`
get this one.

## Flags

- `CC="${CC:-cc}"` — Names the C compiler for building mkitalic, from the mkbold-mkitalic source.
  Its makefile names `gcc` outright, and this makes it use the tree's compiler instead. mkitalic
  slants a BDF font, which is where the two italic faces come from. It is a build tool only and is
  not installed.
- `-f 'Terminus (TTF)'` — Sets the family name of each face. It goes with `-n "$fname"`, the
  PostScript name (`TerminusTTF`, `TerminusTTF-Bold`, …), and `-N "$nice"`, the display name.
  These are the names upstream's own `mkttf.sh` gives the faces.
- `-C` — Appends text to the copyright each face takes from its BDF: the build year, the author
  and the SIL Open Font License notice, as `mkttf.sh` does. The year comes from
  `SOURCE_DATE_EPOCH`, not from the clock, so two builds of one recipe give the same file.
- `-e AX86` — Sets the vendor ID in the font's OS/2 table, a four-character code that names who
  made the font. `AX86` is upstream's own; mkttf's default is FontForge's `PfEd`.
- `-A ' -a 0'` — Passes `-a 0` to potrace. That sets its corner threshold to zero, so every corner
  of the traced outline stays sharp, as a pixel font's should.
- `-V "$version"` — Sets the font version written into each face. It is mkttf's release number for
  this Terminus, which is `version` in `kpkgbuild`, and it differs from the Terminus release
  `_terminus`.
- `-O` — Has mkttf set the style bits itself, from the face's weight and name. The style bits are
  two fields that mark a face as regular, bold or italic: `fsSelection` in the OS/2 table and
  `macStyle` in the head table. Newer FontForge releases leave both to the script that builds the
  font.

## Notes

Upstream ships a script, `mkttf.sh`, that drives the whole conversion. `build.sh` does not run it,
because the script stamps the clock's year into every face, so the file would depend on when it
was built. `build.sh` runs the script's steps itself, with the same `mkttf.py` arguments.

The build works on a copy of the BDF files in `$SRC_ROOT/bdf`, rather than in the source
directory. The italic BDFs are written there too.

mkttf.py's default tracer is `potrace-wrapper.sh`. It enlarges each glyph with ImageMagick's
`magick` before potrace sees it. That is why [imagemagick](#port-imagemagick) is in `depends`
beside [potrace](#port-potrace) and [fontforge](#port-fontforge).

The four faces are installed in `/usr/share/fonts/TTF`. mkttf's distribution licence is installed
as the package's `COPYING`.
