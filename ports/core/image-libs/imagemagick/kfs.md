## About
[ImageMagick]{.idx} converts, edits and composes images, with `magick`, `convert`, `identify` and
its libraries. Many ports link it, [darktable](#port-darktable) and [digikam](#port-digikam) among
them.

## Flags
- `ac_cv_path_PSDelegate=gs` — Run Ghostscript by name. configure would record its path, and a font
  table for fonts that no port installs.
- `--without-gcc-arch` — Do not tune for the build machine's processor.
- `--with-lcms` — Without it `-profile` is accepted and ignored.
- `--with-raqm` — Without it Arabic and Indic text comes out as unjoined letters.
- `--with-rsvg` — Draw SVG with [librsvg](#port-librsvg), not the built-in renderer.
- `--without-perl` — Build no Perl binding.
- `--without-lqr`, `--without-uhdr`, `--without-dmr`, `--without-fpx`, `--without-wmf` — None is a
  port.
- `--without-gslib`, `--without-gvc` — PostScript goes through the `gs` program.

## Notes
Every other `--with-` only asks for a library. A missing one drops its format without an error, so
keep them all in `depends`.

Fonts come from fontconfig alone. `-font Helvetica` fails; use `Liberation-Sans`.

`build.sh` deletes the font tables `type-*.xml`, which name files that no port installs. It stops
first if `type.xml` includes one: configure found a font directory it should not have. Do not pass
`--with-dejavu-font-dir`.

Upstream's version has a hyphen before the last field, which a KDOS version may not. `_imver`
rebuilds it for the URL.
