## About
[DjVuLibre]{.idx} is the reference implementation of DjVu, a document format for scanned pages.
DjVu stores text, line art and photographs as separately compressed layers.

The port installs two things:

- `libdjvulibre`, the library other programs link to read DjVu files. In KDOS those are
  [Okular](#port-okular), [ImageMagick](#port-imagemagick), [kio-extras](#port-kio-extras) and
  [gImageReader](#port-gimagereader).
- The command-line tools. `ddjvu` renders pages to images. `djvused` edits a document's
  structure, text and annotations. `c44` and `cjb2` encode photographs and bilevel
  (black-and-white) scans.

## Flags
- `--with-jpeg`, `--with-tiff` — Link [libjpeg-turbo](#port-libjpeg-turbo) and
  [libtiff](#port-libtiff). Each is on by default and works as a link probe: configure tries to
  link the library, builds without it when the probe fails, and says so only in the configure
  summary. Without JPEG, the library cannot decode a layer stored as JPEG and `c44` cannot read
  a JPEG file. Without TIFF, `ddjvu` cannot write TIFF and `cjb2` cannot read it. Both libraries
  are in `depends`.
- `--enable-xmltools` — Builds `djvutoxml` and `djvuxmlparser`, which export a document's text
  and annotations as XML and apply them back. This is upstream's default; the recipe states it.
- `--enable-desktopfiles` — Installs the DjVu MIME type definition, which tells the desktop what
  a DjVu file is, and its icons. This is upstream's default; the recipe states it. When
  configure finds `rsvg-convert`, the icons are rasterised (drawn as pixel images) from
  `djvu.svg`. Otherwise the prebuilt PNGs in the tarball are installed.
  [librsvg](#port-librsvg) is in `depends` so that `rsvg-convert` is found.

## Patches
- `djvuport-stack-overflow.patch` — Makes `DjVuPortcaster::id_to_file()` remember the id it is opening, and throw "recursive opening of the same file (corrupted file?)" when it is asked for the same id again before it returns. Without the patch, a corrupted multi-page document whose component refers to itself recurses until the stack overflows and the program crashes.
