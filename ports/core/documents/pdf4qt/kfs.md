## About
[PDF4QT]{.idx} is a suite of PDF programs built on Qt 6, with its own rendering library. It has
four tools, and each is its own program:

- a viewer (`Pdf4QtViewer`);
- an editor that annotates, redacts, fills forms and signs (`Pdf4QtEditor`);
- PageMaster, for merging, splitting and reordering pages (`Pdf4QtPageMaster`);
- Diff, for comparing two documents (`Pdf4QtDiff`).

A fifth program, `Pdf4QtLaunchPad`, lets you choose between them. PDF4QT requires
[blend2d](#port-blend2d), a 2D vector rasteriser, [clipper2](#port-clipper2), a polygon clipping
library, and [onetbb](#port-onetbb) at configure time. It reads text aloud through Qt Speech.
The port is built without PDF4QT's text recognition (OCR).

## Flags
- `-D PDF4QT_BUILD_TESTS=OFF` — build no unit tests. Upstream builds them by default.
- `-D PDF4QT_ENABLE_OCR=OFF` — build without the OCR library, `libPdf4QtOcrTesseract.so`, and
  without the language models that come in the source. Upstream's default is on, and it looks for
  [tesseract](#port-tesseract) with `find_package(Tesseract CONFIG)`. That search cannot succeed
  in this tree: tesseract's CMake package file asks for a CMake package named `Leptonica`, and
  the [leptonica](#port-leptonica) port is built with `configure`, which installs `lept.pc` and
  no CMake package. Left on, upstream would only warn and build without OCR, so the flag states
  what the build produces.
- `-D PDF4QT_INSTALL_DEPENDENCIES=OFF` — do not copy the third-party libraries into the install,
  and with `-D PDF4QT_INSTALL_QT_DEPENDENCIES=OFF` do not copy Qt either. Upstream turns both on
  for a vcpkg build, which bundles its libraries. Here every library is a port.
- `-D PDF4QT_INSTALL_TO_USR=OFF` — do not add upstream's own `usr/` level under the install
  prefix. With `CMAKE_INSTALL_PREFIX=/usr` that extra level would install into `/usr/usr`.
  Upstream turns it on only for a vcpkg build.

## Patches
- `openssl4.patch` — ports the certificate and signature code in `Pdf4QtLibCore` to OpenSSL 4, and without it the build fails against the tree's [openssl](#port-openssl), which is OpenSSL 4. It makes three changes. Pointers to `X509_NAME`, `X509_NAME_ENTRY`, `ASN1_STRING`, `ASN1_TYPE` and `X509_PUBKEY` are declared `const`, because OpenSSL 4's accessors return them as `const`. An `ASN1_STRING`'s bytes and length are read through `ASN1_STRING_get0_data()` and `ASN1_STRING_length()` instead of its `data` and `length` fields. A new self-signed certificate builds its name in a fresh `X509_NAME` and sets it with `X509_set_subject_name()`, because under OpenSSL 4 the subject that `X509_get_subject_name()` returns is `const` and cannot be written to.

## Notes
Upstream installs a desktop entry for each program. A desktop entry is the small file that puts
a program in the application menu and says which file types it opens. `build.sh` writes its own
entries over upstream's, with two differences:

- Each entry has a `StartupWMClass`, which upstream's entries lack.
- The LaunchPad's entry loses upstream's `%f` and its claim on `application/pdf`, so the
  LaunchPad is not offered for opening a PDF. It gains `NoDisplay=true`, so the menu leaves it
  out.

The rest is as upstream has it. The Viewer's and Editor's `Exec` lines carry `%f` and Diff's
carries `%F`, so a file opened from the file manager reaches the program, and those three claim
`application/pdf`. PageMaster takes no file and claims no type.
