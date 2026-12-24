## About
libwpd is a library that reads documents written by the WordPerfect word processor. It replays
what it reads through the [librevenge](#port-librevenge) document interface.
[libreoffice](#port-libreoffice) and [abiword](#port-abiword) use it to import `.wpd` files, and
[libwpg](#port-libwpg), the WordPerfect graphics importer, builds on it. The package also
installs three command-line converters, `wpd2text`, `wpd2html` and `wpd2raw`.

## Flags
- `--enable-tools` — Build and install the three command-line converters under `src/conv`. It is
  configure's default.
- `--disable-fuzzers` — Build no fuzzing programs, which test a parser by feeding it random
  input. This is also the default.
- `--disable-werror` — Do not treat compiler warnings as errors, so a warning cannot stop the
  build. This is also the default.
- `--without-docs` — Generate no Doxygen API documentation.

## Patches
- `libwpd-gcc11.patch` — Include `<cstddef>`, the standard header that declares `size_t`, at the top of `src/lib/WPXContentListener.cpp` and `src/lib/WPXTable.cpp`. Both files compile code that uses `size_t` unqualified (`WPXTable.h` declares `getCell(size_t, size_t)` after including only `<vector>`), and libstdc++'s `<vector>` does not declare it, so the two files fail to compile without the include.
