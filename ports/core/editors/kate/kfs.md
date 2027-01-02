## About
KDE's text editor for code, with a terminal, Git, SQL and language server plugins.

## Flags
- `-D_DEFAULT_SOURCE` — The bundled readtags is built with `-std=c99`, where musl hides `strdup`.
- `-D BUILD_kwrite=OFF` — KWrite is the same editor in a simpler window.
- `-D BUILD_compiler-explorer=OFF` — The plugin sends the open file to a web service.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Keychain=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Gpgmepp=ON` — Without
  them, a missing library drops the SQL or the GPG plugin.

## Notes
The `find` in `build.sh` removes the translated manual pages, which kpkg keeps.
