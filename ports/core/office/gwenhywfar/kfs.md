## About
The helper library under [aqbanking](#port-aqbanking): TLS, key files, and dialogs in Qt 6 for
[kmymoney](#port-kmymoney) and GTK 3 for [gnucash](#port-gnucash).

## Flags
- `--with-guis="qt6 gtk3"` — The default is Qt 5 and GTK 3.
- `--disable-binreloc` — Look for data in `/usr`, not beside the running program.
- `QT_LIBS="$(pkg-config --libs Qt6Widgets)"` — configure's own list links no Qt library, and programs then fail to start.

## Notes
`moc` and `uic` are in `/usr/lib/qt6/bin`, so `build.sh` adds it to `PATH`.
