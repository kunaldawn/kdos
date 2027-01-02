## About
A GTK word processor. It reads Word documents through [wv](#port-wv), and
[goffice](#port-goffice) draws its charts.

## Flags
- `--enable-spell` — Otherwise spell checking is dropped when [enchant](#port-enchant) is missing.
- `--enable-plugins` — Name every plugin, so that a missing library stops configure. Left out are
  those that only reach network services and those whose library is not a port.
- `--with-goffice` — Use the port, not the copy in the source.
- `--without-libical` — configure would pick up the [libical](#port-libical) port, which needs
  Redland to be of use. Redland is not a port.

## Patches
- `enchant-2-pkgconfig.patch` — Makes configure look for `enchant-2`.
- `enchant.patch` — Moves the spell checker to the Enchant 2 API.
- `musl-1.2.3.patch` — Writes `(char) 0` for `(char) NULL`, which does not compile with musl's `NULL`.

## Notes
- Apply the patches before `autoreconf`. Otherwise the new configure asks for Enchant 1 and stops.
- Do not name the `rsvg` plugin. The GTK front end draws SVG itself, and the plugin would be built
  with no compiler flags.
- The menu entry claims only AbiWord's own type. The shared office types belong to LibreOffice, and a
  second claim opens them in whichever entry sorts first.
