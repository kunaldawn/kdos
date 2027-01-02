## About
[Qt 5]{.idx} is the previous major release of Qt, kept for the ports that build against nothing newer.
Everything is under `qt5` names, beside [qt6-qtbase](#port-qt6-qtbase).

## Flags
- `OPENSSL_LIBS` — link the libraries of [openssl3](#port-openssl3) by path; `-lssl` would find
  OpenSSL 4, for which Qt 5 does not compile.
- `-no-feature-gssapi`, `-no-sql-psql` — leave out two libraries that link OpenSSL 4.
- `-no-reduce-relocations` — otherwise Qt's headers refuse every program not built with `-fPIC`.
- `-qt-libmd4c` — use the bundled Markdown parser, which is not a port.
- `EXTRA_LFLAGS="$LDFLAGS"` — the only way the tree's link flags reach `qmake` itself.

## Patches
- `qt5-base-cflags.patch` — takes the compiler and linker flags from the environment.
- `lfs64.patch` — uses `stat`, `open` and the rest in place of the `*64` names musl hides.
- `egl-x11.patch` — makes the EGL on X11 test pass without opening a display.
- `qt-musl-iconv-no-bom.patch` — names the byte order of UTF-16, as on FreeBSD.

## Notes
`openssl3` installs no headers, so `build.sh` generates them from OpenSSL's source. Keep the `./config`
options and the version the same as that port's: with others QtNetwork calls what the library lacks.

Nothing a Qt 5 program loads may link OpenSSL 4. musl has one symbol namespace, and the two libraries
would resolve each other's calls.

`qmake` is built with `-g` whatever the flags say, so `build.sh` strips it.
