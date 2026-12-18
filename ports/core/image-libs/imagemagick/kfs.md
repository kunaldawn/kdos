## About

[ImageMagick]{.idx} converts, edits and composes raster images, pictures stored as a grid of
pixels. You use it from the command line (`magick`, with `convert`, `mogrify`, `identify` and the
other classic names), and programs use it through its MagickCore and MagickWand libraries. Many
ports depend on it, among them
[darktable](#port-darktable), [digikam](#port-digikam), [libvips](#port-libvips) and
[zbar](#port-zbar).

## Flags

Two of ImageMagick's own words appear below. A delegate is an outside library or program that
ImageMagick hands a format to. A coder is the code that reads or writes one format.

- `ac_cv_path_PSDelegate=gs` — Name the Ghostscript delegate by its bare name. Left to itself,
  configure looks for `gs` on the build machine. When it finds it, it writes the absolute path
  into `delegates.xml` and adds a `type-ghostscript.xml` font table naming
  `/usr/share/ghostscript/fonts/`, which the [ghostscript](#port-ghostscript) port does not
  install. With the name pinned, the delegates run `gs` from `PATH`, and no font table names files
  that are not there, whatever was built first.
- `--without-gcc-arch` — Compile for the baseline processor the rest of the tree uses. Otherwise
  configure guesses the build machine's processor and adds `-march`/`-mtune` for it.
- `--without-modules` — Build every coder into the libraries instead of as loadable modules. This
  is upstream's default.
- `--with-threads` — Use POSIX threads, so operations run on several cores.
- `--with-png`, `--with-jpeg`, `--with-tiff`, `--with-webp`, `--with-zlib`, `--with-bzlib`,
  `--with-lzma`, `--with-zstd`, `--with-zip`, `--with-xml`, `--with-freetype`,
  `--with-fontconfig`, `--with-pango` — Name each delegate. configure answers a missing library
  by disabling the feature rather than failing. A delegate left to detection therefore gives a
  build that succeeds and cannot read the format, or one that has the format only because its port
  happened to be built first.
- `--with-lcms` — Build the ICC colour engine, [lcms2](#port-lcms2). Without it `-profile` is
  accepted and ignored.
- `--with-heic` — HEIC and AVIF, what a phone camera writes, through [libheif](#port-libheif).
- `--with-jxl` — JPEG XL, through [libjxl](#port-libjxl).
- `--with-raw` — Camera RAW files (CR2, NEF, ARW, DNG) through [libraw](#port-libraw).
- `--with-openjp2` — JPEG 2000, through [openjpeg](#port-openjpeg).
- `--with-openexr` — OpenEXR high-dynamic-range images.
- `--with-rsvg` — Render SVG through [librsvg](#port-librsvg) instead of ImageMagick's internal
  MSVG renderer.
- `--with-raqm` — Shaped, bidirectional text for `label:`, `caption:` and `-annotate`, through
  [libraqm](#port-libraqm). Without it Arabic and Indic scripts come out as unjoined glyphs.
- `--with-fftw` — The `-fft` and `-ift` operators, through [fftw](#port-fftw).
- `--with-djvu` — DjVu documents, through [djvulibre](#port-djvulibre).
- `--with-jbig` — JBIG bi-level images, through [jbigkit](#port-jbigkit).
- `--without-x` — No X11 display (`display`, `animate`, `import`) and no X11 delegates.
- `--without-perl` — No PerlMagick.
- `--without-lqr`, `--without-uhdr`, `--without-dmr`, `--without-fpx`, `--without-wmf` — No
  liquid rescale, no Ultra HDR, no MagickCache digital media repository, no FlashPIX and no
  Windows Metafile support. liblqr, libultrahdr, MagickCache, libfpx and libwmf are not ports.
- `--without-gslib`, `--without-gvc` — Do not link the Ghostscript library or Graphviz's `gvc`.
  PostScript and PDF still go through the `gs` delegate.
- `--disable-docs` — Install no HTML documentation. `build.sh` checks afterwards that
  `/usr/share/doc/ImageMagick-7/www` is absent.

## Notes

**Fonts.** `/etc/ImageMagick-7/type.xml` is the one font table ImageMagick reads, and it includes
no other table. Every font ImageMagick names therefore comes from fontconfig, the system's font
lookup library, which `--with-fontconfig` builds in. `magick -list font` lists every face the
system has, and `-font DejaVu-Sans` or a file path selects one.

A PostScript base name is no font here: `-font Helvetica` stops with `unable to read font`. Use
`Liberation-Sans`, `Liberation-Serif` and `Liberation-Mono` instead. They are metric-compatible
with Helvetica, Times and Courier.

Upstream's own font tables reach the package in two steps:

- configure writes an include into `type.xml` for each upstream table whose font directory it
  finds or is given.
- `make install` installs every table (`type-apple.xml`, `type-dejavu.xml`,
  `type-ghostscript.xml`, `type-urw-base35.xml`, `type-urw-base35-type1.xml` and
  `type-windows.xml`) whether `type.xml` includes it or not.

With no include, nothing reads these tables, and each names font files that no port installs.
Someone reading `/etc/ImageMagick-7` would take them for fonts the system has, so `build.sh`
deletes them. Before that it checks that `type.xml` holds no `<include`, and the build fails if it
does. configure finds a font directory by the files in it, and a tree that gained one would
otherwise ship a `type.xml` naming a table the package does not have.

`type-dejavu.xml` is not a table of DejaVu faces. It maps the PostScript base names (`Helvetica`,
`Times-Roman`, `AvantGarde-Book` and the rest) to URW base-35 files such as
`NimbusSans-Regular.ttf`, which no port installs. The recipe therefore passes no
`--with-dejavu-font-dir`, and none of the directories configure searches for it exists here.

Upstream's release numbers carry a hyphen before the last field, which a KDOS version may not (see
[kpkgbuild](../../../../docs/kdos/05-developer/writing-ports.md#kpkgbuild)). The recipe's
`version` is the dotted form, and the `_imver` helper rebuilds the hyphenated one for the
`source` URL.
