## About

[gLabels]{.idx} designs and prints labels, business cards and envelopes, and fills them in from a CSV
file.

## Flags

- `CFLAGS="$CFLAGS -fcommon -Wno-error=incompatible-pointer-types"` — two headers define a variable, and some pointer conversions are errors for GCC.
- `--disable-schemas-compile` — kpkg builds that index.
- `--without-libzint` — this backend calls `ZBarcode_Render`, which the [zint](#port-zint) port does not have.
- `--without-libbarcode`, `--without-libiec16022`, `--without-libebook` — none is a port.
- `--with-libqrencode` — QR codes, through [qrencode](#port-qrencode).

## Notes

- Without `xml-unzip.patch` no saved label opens: the file is compressed, and libxml2 unpacks it only
  when asked.
- The window's app id is `glabels-3`, so the desktop entry has that name and not upstream's
  `glabels-3.0`.
