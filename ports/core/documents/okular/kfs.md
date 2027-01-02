## About
Okular is KDE's document viewer: PDF through [poppler](#port-poppler), DjVu, EPUB, PostScript, Markdown
and comic books. Other KDE programs embed it to show a document.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6MultimediaWidgets=ON` — without it, sound and video in a document
  drop out with no error.

## Notes
`-D_GNU_SOURCE` is needed: the SyncTeX parser calls `asprintf`, which musl hides otherwise.

kpkg does not remove the translated manual pages that Okular installs, so `build.sh` does.
