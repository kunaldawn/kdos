## About
[RKWard]{.idx} is a KDE window for the [R](#port-R) statistics language, with a console, a script editor, a data
editor and dialogs for common analyses.

## Flags
- `-D FORCE_WITH_QWEBENGINE=ON` — Stops configure when QtWebEngine is missing, and does not use QtWebView
  instead.
- `-D R_EXECUTABLE=/usr/bin/R` — The path is also compiled in, to start R with.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KDSingleApplication-qt6=ON` — Otherwise a missing
  [kdsingleapplication](#port-kdsingleapplication) means the copy in the source.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON` — Keeps the crash handler.

## Notes
- **Keep the `test` for `rkward.tgz`.** RKWard installs its own R package from that file at first start and
  after each upgrade, in `~/.rkward`.
- **The entry is ours**, to set the window class.
