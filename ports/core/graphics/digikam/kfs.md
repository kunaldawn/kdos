## About

digiKam is KDE's photo library: albums, tags, faces, camera import, RAW files and an image editor.
showFoto is the editor on its own. The collection is in SQLite.

## Flags

- `-D CMAKE_C_EXTENSIONS=ON` — With `CMAKE_C_STANDARD=99`, builds C as GNU C99; KDE's strict C99
  hides `fileno` and `strdup`, and the panorama parser does not compile.
- `-D ENABLE_MARIADBSUPPORT=OFF` — [qt6-qtbase](#port-qt6-qtbase) has no MySQL driver.
- `-D ENABLE_INTERNALMARIADB=OFF` — No port provides `mysqld`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Jasper=ON` — With its like, stops the build when the library of a
  tool is missing; upstream builds without the tool.

## Notes

- **The face models must match `core/data/dnnmodels/dnnmodels.conf`** in name and size. They are the
  three later sources. One that differs counts as missing, and digiKam offers to download it. Check
  the list at each bump.
- `build.sh` replaces both desktop entries. showFoto's claims no MIME type: a second claim makes the
  default whichever entry sorts first.
