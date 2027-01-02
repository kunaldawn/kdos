## About
Tokodon is KDE's client for Mastodon and other fediverse servers. Account tokens are kept in the
Secret Service.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KUnifiedPush=ON` — Stop when [kunifiedpush](#port-kunifiedpush) is
  missing. Push messages would be left out silently.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebView=ON` — The same for login inside the application, which
  needs [qt6-qtwebview](#port-qt6-qtwebview).

## Notes
configure stops when a QML module that the pages import is missing,
[kdeclarative](#port-kdeclarative)'s `org.kde.kquickcontrolsaddons` among them.
