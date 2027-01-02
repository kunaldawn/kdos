## About
[DjVuLibre]{.idx} is the library and tools for DjVu, a format for scanned pages. [Okular](#port-okular),
[ImageMagick](#port-imagemagick), [kio-extras](#port-kio-extras) and [gImageReader](#port-gimagereader)
link it.

## Patches
- `djvuport-stack-overflow.patch` — refuses a file whose component refers to itself, which otherwise recurses until the program crashes.

## Notes
`--with-jpeg` and `--with-tiff` do not make a missing library an error. Without it, configure builds a
library that cannot read such a layer. Keep both in `depends`.
