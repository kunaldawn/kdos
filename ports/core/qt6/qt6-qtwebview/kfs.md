## About
Qt WebView shows a web page in a Qt Quick program, through [qt6-qtwebengine](#port-qt6-qtwebengine).
[tokodon](#port-tokodon) uses it.

## Flags
- `-DFEATURE_webview_webengine_plugin=ON` — stop without Qt WebEngine; upstream then installs a module
  that can show nothing.

## Notes
It uses Qt WebEngine's private libraries, so the two must be made for the same Qt release. Move them
together.
