## About

[gLabels]{.idx} is a program for designing and printing labels, business cards and envelopes on
standard label sheets. A design can hold text, images and barcodes, and mail merge fills it in
from a CSV file. It is built on the GTK 3 toolkit, and its program is `glabels-3`.

## Flags

- `CFLAGS="$CFLAGS -fcommon -Wno-error=incompatible-pointer-types"` — adds two compiler flags
  that the source needs to build. `-fcommon` is there because two of gLabels' headers define a
  global variable instead of declaring it, so every object that includes one carries its own
  definition; GCC's default, `-fno-common`, makes the link fail on the duplicates, and `-fcommon`
  merges them. `-Wno-error=incompatible-pointer-types` turns the pointer conversions between
  incompatible types, which GCC rejects as errors, back into warnings.
- `--disable-gtk-doc` — builds no gtk-doc API reference for libglabels, the library gLabels
  installs with the program.
- `--disable-schemas-compile` — does not run `glib-compile-schemas` at install time. That tool
  builds the cache of GSettings schemas, the descriptions of programs' settings. kpkg rebuilds
  the shared GSettings schema cache after an install as one of its
  [shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).
- `--without-libzint` — builds no Zint barcode backend. gLabels' backend calls
  `ZBarcode_Render`, which the library of [zint](#port-zint) does not have, so configure would
  not find it and the backend could not build against the port.
- `--without-libbarcode`, `--without-libiec16022`, `--without-libebook` — build no GNU Barcode
  backend, no libiec16022 DataMatrix backend and no Evolution address book for mail merge. None
  of the three is a port.
- `--with-libqrencode` — makes QR codes through [qrencode](#port-qrencode). The other barcode
  types come from gLabels' built-in encoders.

## Notes

A `.glabels` file is gzipped XML, and libxml2 decompresses a file only when the parser is asked
to. `xml-unzip.patch` makes that request; without it every saved label fails to open.

Only the English help under `/usr/share/help/C` is kept.

The program has no GtkApplication and calls no `set_prgname`, so its Wayland app id, the name a
window identifies itself by, is the program name, `glabels-3`. `build.sh` replaces upstream's
desktop entry, the file that puts a program in the application menu. Upstream's is
`glabels-3.0.desktop`, named "gLabels Label Designer 3" and with no `StartupWMClass`. The
replacement is `glabels-3.desktop`, which names that id in `StartupWMClass`.
