## About
Stellarium is a planetarium that draws the sky as it looks from any place at any time, to the eye or
through a telescope. Its plugins drive a telescope, follow satellites and show eyepiece views.

## Flags
- `-D ENABLE_SHOWMYSKY=0` — On, the build downloads ShowMySky, which is not a port.
- `-D ENABLE_QTWEBENGINE=0`, `-D USE_PLUGIN_ONLINEQUERIES=0` — The plugin links the web engine whenever it
  finds it, and the recipe does not depend on it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_GPS=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_exiv2=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_NLopt=ON` — A missing library stops configure; NLopt would otherwise be
  downloaded.
- `-D PREFER_SYSTEM_INDILIB=0` — Builds the INDI client from the fetched source, never an installed one.
- `-D CPM_QXlsxQt6_SOURCE="$SRC_ROOT/QXlsx-$_qxlsx"`, `-D CPM_indiclient_SOURCE="$SRC_ROOT/indi-$_indi"`,
  `-D CPM_md4c_SOURCE="$SRC_ROOT/md4c-release-$_md4c"` — Point the build's downloader at the fetched copies.
- `-D FETCHCONTENT_FULLY_DISCONNECTED=ON` — Downloads nothing.

## Notes
- **Three sources move with a bump.** `_qxlsx`, `_indi` and `_md4c` are the versions Stellarium's own
  CMake names, with the same hashes.
- **kpkg does not unpack a zip**, so `build.sh` unpacks QXlsx and INDI itself.
- **Keep the entry's name**, `org.stellarium.Stellarium.desktop`: it is the app id, and the metainfo
  names it.
