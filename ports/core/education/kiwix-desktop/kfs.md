## About
A reader for ZIM archives, the offline copies of Wikipedia and other sites. It reads them with
[libkiwix](#port-libkiwix) and draws pages with Qt WebEngine.

## Flags
- `-after QMAKE_CXXFLAGS+=-Wno-error` — The project file appends `-Werror` behind the command line, so
  only `-after` can undo it.

## Notes
- [aria2](#port-aria2) is in `depends` because Kiwix starts `aria2c` at every start. Without it, an
  error dialog opens and there are no downloads.
- The menu entry must be named `org.kiwix.desktop.desktop`, after the window's app_id. KWin finds the
  icon by that name, and `kde-mimeapps.list` and the metainfo use it too.
