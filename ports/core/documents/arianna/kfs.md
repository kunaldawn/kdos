## About

Arianna is KDE's reader for EPUB, a common ebook format. It has two parts:

- A library. It finds the books on the machine, groups them by author, series and publisher, and
  remembers how far you have read each one.
- A reader, with search, a table of contents and its own colour themes.

The pages are drawn by foliate-js, a renderer written in JavaScript that is shipped in the
source. It runs inside a Qt WebEngine view, which is a web browser engine embedded in the
program. Arianna hands the open book to that view through an HTTP server of its own. The
server is bound to `127.0.0.1`, the address that only programs on the same machine can reach,
and it is guarded by a random token.

When [calibre](#port-calibre) is installed, calibre's viewer is the program the desktop opens an
EPUB with by default (`/usr/share/kdos/xdg/kde-mimeapps.list`). You start Arianna from its own
menu entry, or choose it with Open With.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineQuick=ON` — Makes Qt WebEngine's QML module, from
  [qt6-qtwebengine](#port-qt6-qtwebengine), a requirement, so that the configure step stops when
  it is missing. Upstream looks for the module without `REQUIRED` but links it unconditionally.
  Without this flag the configure would succeed and the link would fail.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON` — Does the same for [baloo](#port-baloo). Upstream
  looks for it as an optional component and links it on every platform but Windows. Through
  Baloo, the library finds the books that Baloo has indexed.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**The JavaScript ships as upstream built it.** The renderer and its helpers are JavaScript, and
they are compiled into the program's resources as upstream ships them. They are foliate-js
itself and the built `pdf.js`, `zip.js`, `fflate.js` and `jszip.min.js` bundles it loads. Built
JavaScript is the class of payload that
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)
lets a port ship as released.

**The HTTP server uses one fixed port.** It listens on port 45961 of the loopback interface
only, so nothing outside the machine reaches it. While another program holds that port, the
reader cannot load a book. The server code is Qt HttpServer, which comes from
[qt6-qthttpserver](#port-qt6-qthttpserver). The single `find_package(Qt6 …)` call makes it a
requirement, together with every other Qt module the program uses.

**One dependency is for run time only.** [kitemmodels](#port-kitemmodels) is in `depends`
because the library view imports its `org.kde.kitemmodels` QML module when the program runs. The
configure step does not look for it.
