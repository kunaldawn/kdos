## About

libkdcraw lets a Qt 6 program open camera raw files, the unprocessed pictures a camera saves. It
is a wrapper around [libraw](#port-libraw): it decodes the raw files and reads the preview
pictures and metadata they carry.

[kdegraphics-thumbnailers](#port-kdegraphics-thumbnailers) draws raw thumbnails through it, and
[gwenview](#port-gwenview) opens raw files with it.

## Notes

The build is upstream's CMake build with its tests off. The tarball has no `po/` directory of
interface translations, so the recipe does without the `KF_SKIP_PO_PROCESSING` switch most other
KDE recipes pass to leave those translations unbuilt.
