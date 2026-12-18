## About

kdesdk-thumbnailers gives translation files a useful preview in the file manager. It holds one
KIO thumbnail plugin, `pothumbnail`. A gettext `.po` catalogue is a text file that holds a
program's messages and their translations into one language. The plugin draws the catalogue's
preview as a chart of its translated, fuzzy and untranslated messages. Dolphin and every other
KIO file view show that chart in place of a generic text icon.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_GettextPO=ON` — Makes `libgettextpo`, the library that reads
  `.po` files, a requirement, so the configure stops when it is missing. Upstream looks for it
  as optional and leaves out `po_thumbnailer/`, the module's only plugin, when it is missing, so the
  package would install nothing. The library and `gettext-po.h` come from
  [gettext](#port-gettext).
- `-D KF_SKIP_PO_PROCESSING=ON` — Passed as every KDE recipe passes it. This module has no `po/`
  directory and calls no `ki18n_install()`, so CMake reports the variable as unused.
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Notes

`BUILD_FUZZERS` stays at its default, off. The fuzzers need static libraries and stop the
configure in a shared build.
