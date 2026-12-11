## About

kdegraphics-mobipocket is a library that reads Mobipocket e-books: `.mobi`, `.prc` and
unencrypted `.azw` files. It gives a program their text and their cover pictures.

[okular](#port-okular)'s Mobipocket generator and the e-book thumbnailer of
[kdegraphics-thumbnailers](#port-kdegraphics-thumbnailers) link it.

## Notes

The tarball has no `po/` directory, the place a KDE project keeps its translations. The recipe
therefore does without the `KF_SKIP_PO_PROCESSING` switch most other KDE recipes pass.

The two `test` lines after the install are a guard. They fail the build when the library or its
CMake package file is missing. Those are the two things its consumers find it by.
