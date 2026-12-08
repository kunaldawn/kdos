## About

libkleo is the KDE PIM library for key management over GnuPG, the program that encrypts and signs
data. KDE programs that show or choose encryption keys share this code. It reaches GnuPG through
[gpgmepp](#port-gpgmepp) and [qgpgme](#port-qgpgme), and it provides:

- the key cache;
- the key selection and certificate widgets;
- the formatting of keys and validity for display;
- the audit-log viewer.

[kleopatra](#port-kleopatra), [mimetreeparser](#port-mimetreeparser) and the KDE mail programs
link it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — build none of the interface translations in `po/`. The image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_QCH=OFF` — build no API documentation in Qt Help format. This is upstream's default,
  named in the recipe.
- `-D USE_UNITY_CMAKE_SUPPORT=OFF` — compile each source file on its own instead of in CMake
  unity batches, where several source files are compiled together as one. This is upstream's
  default, named in the recipe.

## Notes

The KDE PIM libraries require one another at the same version. `messagelib` and `merkuro` find
libkleo, [kmbox](#port-kmbox) and [mimetreeparser](#port-mimetreeparser) at exactly their own
release, so the four are bumped together.
