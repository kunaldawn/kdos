## About
Poppler reads PDF files. [okular](#port-okular), [texstudio](#port-texstudio) and
[krita](#port-krita) use its Qt 6 binding, and [timg](#port-timg) its GLib one.
[recoll](#port-recoll) runs its `pdftotext`, and without it indexes no PDF and reports success.

## Flags
- `-DENABLE_QT5=OFF` — nothing builds poppler against Qt 5.
- `-DBUILD_CPP_TESTS=OFF` — each binding has its own test switch, and `BUILD_TESTING` is not one of them.
- `-DENABLE_UNSTABLE_API_ABI_HEADERS=ON` — installs the private headers that [gdal](#port-gdal)
  compiles against.
- `-DENABLE_NSS3=OFF` — leaves GPG as the only signature backend; NSS, when built, becomes the default.
- `-DENABLE_LIBCURL=OFF` — leaves out loading a document over HTTP.

## Notes
Poppler turns the GLib binding off in silence when cairo, GLib or gobject-introspection is missing. The
three checks at the end of `build.sh` make that a failed build.

Build gdal again with every new version. It uses headers that upstream changes without notice.
