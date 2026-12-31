## About

`kdos-migrate` helps a person who comes from Windows. It installs two applications.

- **Move from Windows**, `kdos-migrate`, copies one Windows account's folders, its browsers'
  bookmarks and its Firefox profile from a Windows volume into your home folder.
- **Windows Program**, `kdos-windows-program`, is what a double-clicked `.exe` or `.msi` opens until
  Wine is installed. It names what does the same job on KDOS.

What each does for the person using it is in
[Move from Windows](../../../docs/kdos/04-programs/plasma-shell.md#move-from-windows).

| Path in the port | What it holds |
|---|---|
| `helper/` | The root helper, in C, and its polkit policy |
| `src/volumes` | The Windows volumes there are, from udev, and one of them held open |
| `src/windowstree` | What is on an open volume: accounts, folders, browsers, Wi-Fi names |
| `src/copier` | The copy, which never replaces a file |
| `src/browsers` | Bookmarks as HTML, and a new Firefox profile |
| `src/programs`, `data/windows-programs.tsv` | Which file name stands for which program |

The helper, `/usr/libexec/kdos-migrate/kdos-migrate-helper`, runs through `pkexec` and does one
thing: it opens one volume read-only and holds it until its standard input ends. It writes nothing
to the volume, and cannot, because it mounts a read-only loop device.

## Flags

- `KDOS_MIGRATE_HELPER` — The path the application gives `pkexec`. It has to be the path the policy
  names, letter for letter, or polkit applies its action for programs it does not know.

## Notes

- **The copy never trusts what Windows wrote.** Symbolic links and junctions are skipped, and the
  helper's mount follows none (`nosymfollow`), so nothing on the volume can lead the copy out of the
  folder chosen or into another.
- **`compatibility.ini` in an imported Firefox profile** is written with a section and no keys. With
  no such file Firefox does not take the profile as its default, and with Windows' own it reports a
  profile from another installation.
- **Adding a program** is a row in `data/windows-programs.tsv`, whose header says what each field
  is. `testing/selftest.sh` fails on a row that names a port, a catalogue row or a web app that does
  not exist.
