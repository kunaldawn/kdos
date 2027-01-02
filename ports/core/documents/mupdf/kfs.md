## About
[MuPDF]{.idx} reads PDF, XPS, EPUB and comic books: the library, the `mutool` command and two viewers,
which run under Xwayland. [aerc](#port-aerc) needs it.

## Flags
- `USE_SYSTEM_LIBS=yes` — links the ports instead of the copies in `thirdparty/`.
- `USE_SYSTEM_GUMBO=no` — keeps the bundled HTML parser; MuJS and lcms2 stay bundled too, because
  upstream wants its own.
- `barcode=yes` — adds `mutool barcode`.
- `tesseract=yes` — adds OCR output to `mutool draw`.
- `archive=yes` — opens CBR, CB7 and tar comics.
- `HAVE_LIBCRYPTO=yes` — signs and checks PDFs; unset, a missing OpenSSL drops it in silence.
- `HAVE_X11=yes` — with `HAVE_GLUT=yes`, makes a missing library an error, not a missing viewer.
- `export CC="gcc -std=gnu11" CFLAGS="${CFLAGS/-std=gnu11/}"` — the makefile gives `CFLAGS` to the C++
  compiler too.

## Notes
There is no configure script, so give the same variables to both `make` calls.

The tarball has the hyphenation archives prebuilt. `build.sh` deletes them and makes them again from the
text patterns. That works only with `HAVE_OBJCOPY`, which embeds the archives themselves.

With the system's [freeglut](#port-freeglut), `mupdf-gl` has no clipboard and reads keys as Latin-1.

The desktop entry claims no `MimeType`, so MuPDF is never offered for a file.
