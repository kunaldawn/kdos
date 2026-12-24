## About

Okular is KDE's document viewer. You use it to read documents, annotate them, fill in forms,
have a document read aloud with text-to-speech, and show one in presentation mode. It opens
these formats, some of them through another port:

- PDF through [poppler](#port-poppler)
- PostScript through [libspectre](#port-libspectre)
- DjVu through [djvulibre](#port-djvulibre)
- EPUB through [ebook-tools](#port-ebook-tools)
- Mobipocket through [kdegraphics-mobipocket](#port-kdegraphics-mobipocket)
- Markdown through [discount](#port-discount)
- XPS, comic book archives, plain text and images

Its KPart, the component other KDE programs load to show a document inside their own window, is
the document view those programs embed.

## Flags

- `-D_GNU_SOURCE` — added to `CFLAGS`. The SyncTeX parser, the only C code in the tree, calls
  `asprintf` and `vasprintf`, which musl (the C library KDOS uses) declares only under
  `_GNU_SOURCE`.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image
  is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D OKULAR_UI=desktop` — Builds the desktop interface only, not the Kirigami mobile one. This
  is upstream's default everywhere except Android; the recipe names it.
- `-D USE_DBUS=ON` — Builds the parts that use D-Bus, the message bus desktop programs talk
  over: opening a document in the instance already running, and holding off the screen saver
  during presentation mode. This is upstream's default on Linux; the recipe names it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6MultimediaWidgets=ON` — Stops the configure when Qt
  Multimedia's widgets module is not found. That module plays the sound and video embedded in a
  document, through [qt6-qtmultimedia](#port-qt6-qtmultimedia). Upstream asks for it as an
  optional component and leaves the media parts out without it.

## Notes

Two steps remove translated documentation:

- The last command in `build.sh` removes every directory under `/usr/share/man` that is not a
  `man<section>` one. Those other directories are where `kdoctools_install()` puts the
  translated manual pages.
- kpkg's language rule removes the translated handbooks.
