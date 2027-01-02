## About

KFileMetaData reads a file's metadata and text, and writes tags and ratings. [baloo](#port-baloo)
indexes what it finds, and [dolphin](#port-dolphin) and [elisa](#port-elisa) show it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_QMobipocket6=ON` — Requires the reader of `.mobi` books.
- `-D CMAKE_DISABLE_FIND_PACKAGE_libappimage=ON` — libappimage is not a port.

## Notes

Every other format's library is optional upstream and drops out in silence, so keep each in
`depends`. [catdoc](#port-catdoc) is run, not linked: without it, old Word, Excel and PowerPoint
files give no text.
