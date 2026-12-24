## About

[gImageReader]{.idx} is a graphical program for OCR (optical character recognition), which
turns a picture of text into text you can edit. It is a front end for the
[tesseract](#port-tesseract) OCR engine, which does the recognition. With it you can:

- scan a page through SANE, the scanner library, or open an image, a PDF or a DjVu file;
- recognise the text;
- correct and spell-check it as plain text or as an hOCR document, from which it can generate a
  PDF.

This build is its Qt 6 interface, `gimagereader-qt6`. PDF input comes through
[poppler](#port-poppler), DjVu input through the `ddjvuapi` of [djvulibre](#port-djvulibre), and
PDF output through [podofo](#port-podofo).

## Flags

- `-D INTERFACE_TYPE=qt6` — builds the Qt 6 interface rather than the Qt 5 or GTK one. It is
  upstream's default, written out.
- `-D ENABLE_VERSIONCHECK=0` — builds without the check at startup that asks the project's
  server for a newer release.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_QuaZip-Qt6=ON` — makes the configuration fail unless it finds
  the Qt 6 CMake package of [quazip](#port-quazip). Upstream looks it up quietly and falls back
  to a QuaZip 5 package or to a bare header search.

## Notes

Tesseract, PoDoFo and SANE are found by `pkg_check_modules` without `REQUIRED`. pkg-config is
the tool that tells a build where an installed library is, and without `REQUIRED` a module it
cannot find does not stop the configuration. For Tesseract and PoDoFo upstream then guesses an
include directory and a `-l` flag. `build.sh` reads `CMakeCache.txt` after the configuration and
stops the build unless pkg-config found all three.

`build.sh` removes the translated manuals, `manual-*.html`, from the package; the English manual
stays.

`build.sh` replaces upstream's desktop entry, the file that puts a program in the application
menu, to drop its `MimeType` line. That line claims images, PDF and HTML, which the image
viewers and the browser open. The Wayland app id, the name a window identifies itself by, is the
executable's name, `gimagereader-qt6`, and the entry names it in `StartupWMClass`.
