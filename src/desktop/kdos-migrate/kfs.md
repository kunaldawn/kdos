## About

Two applications for a person who comes from Windows. **Move from Windows** copies folders, bookmarks and a
Firefox profile from a Windows volume. **Windows Program** opens when you double-click an `.exe` and names
what does its job here. See
[Move from Windows](../../../docs/kdos/04-programs/plasma-shell.md#move-from-windows).

## Flags

- `KDOS_MIGRATE_HELPER` — must be the path that the polkit policy names, letter for letter, or polkit treats the helper as a program it does not know.

## Notes

- The helper runs as root. It opens one volume read-only, through a read-only loop device, and holds it
  until its standard input ends.
- The copy skips symbolic links and junctions, and the mount follows none. Otherwise a volume could lead
  the copy out of the chosen folder.
- `compatibility.ini` in an imported Firefox profile has a section and no keys. Without the file Firefox
  does not take the profile as its default; with the one from Windows it says the profile belongs to
  another installation.
- To add a program, add a row to `data/windows-programs.tsv`. `testing/selftest.sh` fails if the row names
  a port, a catalogue entry or a web app that does not exist.
