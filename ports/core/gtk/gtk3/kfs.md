## About
GTK 3 is the toolkit of [gimp](#port-gimp), [inkscape](#port-inkscape), [firefox-esr](#port-firefox-esr),
[libreoffice](#port-libreoffice) and others. It installs beside [gtk4](#port-gtk4). Only applications
use it; the desktop
[is Qt](../../../../docs/kdos/01-philosophy/principles.md#applications-bring-their-own-toolkit).

## Flags
- `XML_CATALOG_FILES=/etc/xml/catalog` — Finds the manual pages' stylesheet in
  [docbook-xsl](#port-docbook-xsl) and not on the network.
- `-Dx11_backend=true` — Without it GTK 3 programs lose their accessibility too.
- `-Dxinerama=yes` — Required, where upstream takes it if found.
- `-Dprint_backends=file,cups` — Stops without [cups](#port-cups); `auto` would drop it.
- `-Dcolord=no` — colord is not a port.
- `-Dbuiltin_immodules=all` — Input methods inside the library. Loadable ones need a cache file that the install
  skips under `DESTDIR`.
- `-Ddemos=false` — No demonstration programs; they are on by default.

## Notes
`settings-portal-gtk-modules.patch` is KDOS's own. Without it a GTK 3 program does not load
`colorreload-gtk-module`, and keeps its old colours after a change of colour scheme. Test that after
each bump.
