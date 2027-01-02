## About

Ghostscript turns PostScript and PDF into pages for a printer, or into another format. The CUPS filters
and [ocrmypdf](#port-ocrmypdf) run `gs`.

## Flags

- `--with-system-libtiff` — links the [libtiff](#port-libtiff) port.
- `--disable-gtk` — `gsx` is built without a window.
- `--with-drivers=ALL` — every output device, printers included.
- `--enable-cups`, `--with-pdftoraster` — the CUPS raster device and its filter.
- `--enable-fontconfig` — finds the fonts that a document names and does not carry.
- `CC="gcc -std=gnu11"` — the C++ files get `CFLAGS` too, so the C standard is named here.

## Patches

- `sprintf-guard.patch` — adds `#undef sprintf` to two files; the tree's fortified `<stdio.h>` removes their own guard, and Ghostscript's header then forbids the call.

## Notes

- Ghostscript uses a bundled library whenever its directory exists, and refuses to mix. `build.sh`
  therefore deletes `brotli`, `freetype`, `jbig2dec`, `jpeg`, `libpng`, `tiff`, `zlib` and `openjpeg`.
- Keep `lcms2mt`, `leptonica` and `tesseract`. The first is a fork of its own, and the OCR device builds
  only from the other two.
- `make so` names the program `gsc`. Everything runs `gs`, which `build.sh` links to it.
