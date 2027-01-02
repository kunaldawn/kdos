## About
GNOME Disks partitions, formats and encrypts drives through [udisks2](#port-udisks2). KDOS has it beside
Plasma's tools for writing and restoring whole-disk images and for speed tests.

## Flags
- `-Dlogind=libelogind` — Asks [elogind](#port-elogind) which seat the session is on.
- `-Dgsd_plugin=false` — It serves only a GNOME session.

## Notes
- **Two image entries are removed.** They would compete with the handler `mimeapps.list` names for disk
  images.
- **The D-Bus service file is removed**, or any program that calls its name starts Disks.
- **The entry is ours**, *Disks (GNOME)*: the menu has another *Disks*.
