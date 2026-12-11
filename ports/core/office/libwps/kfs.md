## About

libwps is a library that reads Microsoft Works documents: word processor, spreadsheet and
database files, from the DOS versions to Works 9. It also reads the Lotus 1-2-3, Quattro Pro and
other old spreadsheet formats it shares code with. It hands what it reads to the calling program
through [librevenge](#port-librevenge)'s interfaces.

Its consumers are Calligra's Works import filter ([calligra](#port-calligra)) and
[abiword](#port-abiword)'s `wordperfect` plugin, which imports Works documents through it. The
package also carries the command-line converters `wps2html`, `wps2text`, `wps2raw`, `wks2csv`,
`wks2text` and `wks2raw`.

## Flags

- `--disable-static` — Build the shared library only. Nothing links the static archive.
- `--disable-werror` — Leave compiler warnings as warnings. This is upstream's default, and the
  recipe states it.
- `--disable-debug` — Upstream's default, stated. It is what puts `-DNDEBUG` on the compile line.
- `--enable-tools` — Build the conversion tools. This is upstream's default, stated. The tools
  need the `librevenge-generators-0.0` and `librevenge-stream-0.0` modules, which
  [librevenge](#port-librevenge) installs.
- `--disable-fuzzers` — Build no fuzzing harnesses, which test a parser with random input. This
  is upstream's default, stated.
- `--without-docs` — Generate no Doxygen API reference.
