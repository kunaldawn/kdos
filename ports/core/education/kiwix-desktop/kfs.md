## About

Kiwix Desktop is a reader for ZIM archives, the offline copies of Wikipedia, Wiktionary, Stack
Exchange and other sites. It has full-text search, tabs and a reading list. It is a Qt 6 program
that renders the pages through QtWebEngine and reads the archives through
[libkiwix](#port-libkiwix) and [libzim](#port-libzim).

## Notes

Downloads from the online catalogue go through [aria2](#port-aria2), a command-line download
program. At every start the download manager has [libkiwix](#port-libkiwix) launch `aria2c` with
its JSON-RPC interface enabled, and then drives it over that interface. Without `aria2c` on
`PATH`, Kiwix opens a "Cannot create downloader" error at every start and offers no downloads.
That is why `aria2` is in `depends`.

`app-id.patch` sets the desktop file name first in `KiwixApp::init()`. Qt gives that name to
every window as its Wayland app id, the name by which a window identifies its program. Upstream
sets it after constructing the content manager. The content manager can open an error dialog of
its own, and that dialog then takes the executable's name, `kiwix-desktop`, which no entry is
named after. The patch is to be offered upstream.

`build.sh` writes the desktop entry, `org.kiwix.desktop.desktop`. A desktop entry is the file
that describes a program to the menu: its name, icon and command. KWin finds a Wayland window's
icon only in the entry whose file name is the window's app id, `org.kiwix.desktop`. The metainfo's
launchable and `/usr/share/kdos/xdg/kde-mimeapps.list` use the same name.
