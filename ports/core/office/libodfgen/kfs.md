## About

libodfgen is a library that writes OpenDocument (ODF) files, the format of office suites such as
LibreOffice. It implements the drawing, presentation, spreadsheet and text interfaces of
[librevenge](#port-librevenge). An import filter that reads a foreign format through librevenge
hands its calls to libodfgen and gets an ODF document back.

In KDOS, Calligra's import filters for Keynote, Microsoft Works and the other librevenge formats
convert through it ([calligra](#port-calligra)).

## Flags

- `--disable-static` — Build the shared library only. Nothing links the static archive.
- `--disable-werror` — Upstream's default, stated: compiler warnings stay warnings, so a newer
  compiler's new warning cannot stop the build.
- `--disable-debug` — Upstream's default, stated. It is what puts `-DNDEBUG` on the compile line;
  `--enable-debug` adds `-DDEBUG -g`.
- `--without-docs` — Build no Doxygen API reference, which the package would drop as an HTML
  manual.

## Patches

The patch, `gcc-15.patch`, comes from Alpine's libodfgen package. `src/OdfGenerator.cxx` uses the
type `uint8_t` without including `<cstdint>`, the header that declares it. GCC 15's libstdc++ does
not declare it through `<memory>` or `<string>`, so without the patch that file does not compile.

## Notes

`configure` requires `libxml2` from [libxml2](#port-libxml2) and the `librevenge-0.0` and
`librevenge-stream-0.0` modules.
