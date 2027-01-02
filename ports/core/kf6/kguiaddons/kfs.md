## About

KGuiAddons holds small helpers for Qt programs: colours, fonts, modifier keys, the clipboard,
recording a shortcut, and whether the desktop is light or dark. [kcolorscheme](#port-kcolorscheme),
[kxmlgui](#port-kxmlgui) and [kio](#port-kio) link it.

## Flags

- `-D BUILD_GEO_SCHEME_HANDLER=OFF` — Registers no web map for `geo:` links. Organic Maps opens
  them, offline.

## Notes

**`help-local-page.patch`.** The base image has no KHelpCenter, so without the patch the Help button
of a KDOS settings page opens nothing. It works through two other ports: the link
[kdos-doc](#port-kdos-doc) installs at `/usr/share/doc/HTML/en/kdos`, and `openurl-local-file.patch`
in [qt6-qtbase](#port-qt6-qtbase), which sends the page to `xdg-open`.

**`release-pending-clipboard-locks.patch`.** Without it a program that used the clipboard can hang
as it quits. To see it, quit a `plasmashell` with a Dictionary widget on the desktop many times;
about one in forty hangs.
