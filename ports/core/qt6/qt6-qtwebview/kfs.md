## About
Qt WebView for Qt 6 shows web content in a Qt Quick item. It does not contain a web engine of
its own: it draws through whichever engine the platform provides. On Linux that engine is Qt
WebEngine, so the module is a thin layer over [qt6-qtwebengine](#port-qt6-qtwebengine). It
consists of the `WebView` QML type and a plugin that renders it with a `WebEngineView`.

In KDOS, [tokodon](#port-tokodon) uses it.

## Flags
- `-DFEATURE_webview_webengine_plugin=ON` — build the Qt WebEngine plugin, the only backend Qt
  WebView has on Linux. Upstream builds it only when it finds Qt WebEngine Core and Quick, and
  without them the module installs with no backend to load. With the switch named, a missing Qt
  WebEngine stops the configure, the step where CMake decides what to build.

## Notes
The port is a module of the Qt set and stays at [qt6-qtbase](#port-qt6-qtbase)'s version. The
plugin links Qt WebEngine's private libraries (`WebEngineCorePrivate`, `WebEngineQuickPrivate`).
Private libraries carry no compatibility promise from one release to the next, so the Qt WebView
of one Qt release is built against the Qt WebEngine made for the same Qt minor release:
[qt6-qtwebengine](#port-qt6-qtwebengine) 6.140 for Qt 6.12. A Qt WebEngine of another line may
fail to compile against it or break it at run time, and both move with the set (see
[How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).

Like every Qt 6 module but `qt6-qtbase`, this port passes no install paths of its own.
