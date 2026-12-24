## About

qutebrowser is a web browser you drive from the keyboard, with Vim-like key bindings. It is
written in Python on PyQt6 and its Qt WebEngine bindings
([python3-pyqt6-webengine](#port-python3-pyqt6-webengine)). Bindings are the layer that lets
Python code call a library written in another language. Qt WebEngine draws the page. The
browser's own interface is a minimal one of a status bar, a tab bar and a command line.

## Patches

- `app-id.patch` — Edits `misc/org.qutebrowser.qutebrowser.desktop`, the desktop entry that puts qutebrowser in the application menu, in two places. First, it changes `StartupWMClass=qutebrowser` to `StartupWMClass=org.qutebrowser.qutebrowser`, the entry's own desktop id, so the panel's lookup by file name and its lookup by window class find the one entry. Second, it cuts the `MimeType=` line, which lists the kinds of file and link the program offers to open, down to `x-scheme-handler/qute`, qutebrowser's own scheme. Upstream also claims HTML, XHTML, XML and RDF, the GIF, WebP, JPEG and PNG image types, `http` and `https`. The web types are Firefox ESR's, their default in `/usr/share/kdos/xdg/kde-mimeapps.list`, and an entry claims a type only where nothing else does (see [desktop entries](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).

## Notes

`pip install` installs only the Python package and its `qutebrowser` command. Everything else is
what upstream's `misc/Makefile` installs.

`build.sh` repeats those `install` lines rather than running the Makefile. The Makefile's
`install` target goes through `setup.py install`, and it depends on a rule that builds the
manual page with `a2x`. The page ships built in the tarball as `doc/qutebrowser.1`, so nothing
has to build it.

The lines install:

- that manual page;
- the desktop entry;
- the AppStream file;
- the hicolor icons at the Makefile's `ICONSIZES` and as SVG;
- every userscript from `misc/userscripts`, under `/usr/share/qutebrowser/`;
- the helper scripts from `scripts/`, also under `/usr/share/qutebrowser/`.

The helpers are named one by one. They are the Makefile's set less `mkvenv.py`, which creates a
local virtualenv with its own PyQt install. Because the names and sizes are written out, a
release that adds or drops a helper script, or an icon size, has to be matched in `build.sh`.
