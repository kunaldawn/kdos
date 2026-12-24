## About
[MuPDF]{.idx} is a library and a set of programs that read PDF, XPS, EPUB, FictionBook, comic
book archives and images. The port installs three things:

- `libmupdf`, the library other programs link against.
- `mutool`, a command-line tool. It can split, merge, draw, extract, clean and sign documents,
  run scripts, and dump a document's text so that `grep` can search it.
- Two viewers. `mupdf-gl` is the full one, with search, annotations, forms and a file dialog.
  `mupdf-x11` is a plain viewer written against Xlib, the basic X11 client library.

Both viewers are X11 programs, so on KDOS they run under Xwayland, the X server that KWin starts
for programs with no Wayland support. [aerc](#port-aerc) lists this port in its `depends`.

## Flags
- `USE_SYSTEM_LIBS=yes` — MuPDF keeps its own copy of many libraries in `thirdparty/`, and a
  `USE_SYSTEM_*` switch for each says whether to link the installed one instead. This flag turns
  on the default for most of them, so they are linked from the system: freetype, harfbuzz,
  jbig2dec, libjpeg, openjpeg, zlib, curl, brotli, leptonica, tesseract, zxing-cpp (with the
  `zint` it links), freeglut, all ports, and gumbo-parser, which the next line turns back off.
  If one of these libraries is not installed, the build stops on a missing header a few files
  in. The defaults it leaves off are lcms2, MuJS, JPEG XR and cmark-gfm; Artifex's own `extract`
  library has no system switch. libarchive has no bundled copy and is always the system's.
- `USE_SYSTEM_GUMBO=no`, `USE_SYSTEM_MUJS=no`, `USE_SYSTEM_LCMS2=no` — Keep three bundled
  copies: gumbo-parser (the HTML5 parser of the EPUB and HTML reader), MuJS (the JavaScript
  interpreter of PDF forms and `mutool run`) and lcms2mt (MuPDF's thread-safe variant of Little
  CMS, a colour management library). Only the first changes the build. `Makethird` already
  leaves MuJS off ("not available") and lcms2 off ("lcms2mt is strongly preferred"), so the
  other two lines only state what happens anyway. MuJS is not a port;
  [gumbo-parser](#port-gumbo-parser) and [lcms2](#port-lcms2) are, for other programs.
- `USE_SYSTEM_ZXINGCPP=yes`, `USE_SYSTEM_GLUT=yes` — Two defaults of `USE_SYSTEM_LIBS`, written
  out so the recipe states them. GLUT is the small toolkit `mupdf-gl` opens its OpenGL window
  with, and the system's GLUT is [freeglut](#port-freeglut). It declares `GLUT_API_VERSION` 4;
  MuPDF's own freeglut fork declares 6. `mupdf-gl`'s clipboard and its Unicode keyboard input are
  compiled only for version 6, so this build has no clipboard and reads keys as Latin-1.
- `barcode=yes` — Build `mutool barcode`, which decodes QR codes and barcodes from a page or an
  image and draws new ones, through [zxing-cpp](#port-zxing-cpp).
- `tesseract=yes` — Build OCR output, which recognises the text in a scanned page. You get it
  from `mutool draw` with an `.ocr.pdf`, `.ocr.txt` or other `.ocr.*` output file. It is built
  on [tesseract](#port-tesseract) and [leptonica](#port-leptonica).
- `archive=yes` — Open CBR, CB7 and tar comic archives through [libarchive](#port-libarchive).
  Like `barcode` and `tesseract`, it stops the build when its library is missing.
- `HAVE_LIBCRYPTO=yes` — Build PDF signing and signature checking on
  [OpenSSL](#port-openssl)'s libcrypto. Left unset, the makefile asks pkg-config (the tool that
  reports which libraries are installed) whether libcrypto is there, and drops both features
  without a word when it is not found.
- `HAVE_X11=yes`, `HAVE_GLUT=yes` — Build both viewers. Left unset, each is a pkg-config probe
  (`x11 xext` for `mupdf-x11`; `gl x11 xrandr` for `mupdf-gl`) that skips its viewer when a
  library is missing. Set, a missing library is a link error.
- `HAVE_OBJCOPY=yes` — Embed the fonts and other resources into `libmupdf` by turning each file
  into an object file with `ld -r -b binary`, instead of compiling the hex dumps (the same files
  written out as C source) under `generated/`. This is the default on Linux, and the recipe
  states it. The hyphenation step below depends on it.
- `build=release`, `prefix=/usr`, `shared=yes` — MuPDF has no configure script. Its makefile
  takes the build type, the install prefix and the request for a shared `libmupdf.so` (the
  library is static by default) on the command line. The recipe passes all three to both the
  build and the install `make`.
- `export CC="gcc -std=gnu11" CFLAGS="${CFLAGS/-std=gnu11/}"` — Move the tree's `-std=gnu11` out
  of `CFLAGS` and into the C compiler's name. MuPDF's makefile compiles its C++ sources (the
  tesseract and zxing-cpp glue) with `$(CXX) $(CFLAGS)`, and a flag that picks a C standard does
  not belong on a C++ compiler's command line; see
  [C flags handed to the C++ compiler](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler).

## Notes
- **The hyphenation archives are rebuilt from source.** The tarball carries
  `resources/hyphen/hyph-std.zip` and `hyph-all.zip`, prebuilt, and a hex dump of one under
  `generated/`. `build.sh` deletes all three and writes the two archives again from the text
  patterns beside them: `hyph-std.zip` from `core/`, and `hyph-all.zip` from `core/` and
  `extra/`. The entries go in path order, carry the fixed timestamp of upstream's
  `scripts/zip.py` and are deflated, so the result is the same from build to build. With
  `HAVE_OBJCOPY` the build links the archives themselves, and nothing prebuilt is left to be
  picked up instead.
- **The fonts are upstream's.** The faces MuPDF compiles into the library are font data, one of
  the payloads that
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)
  exempts.
- **The menu entry.** `build.sh` writes `mupdf-gl.desktop`, the file that puts the viewer in the
  application menu, and installs upstream's PNG icons into `hicolor`. The entry names no
  `MimeType`, so it is never offered as the opener of a file type and `kde-mimeapps.list` never
  has to rank it. freeglut sets no `WM_CLASS` on its window, so the entry has no
  `StartupWMClass` either.
