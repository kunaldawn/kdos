## About

Makes the offline library a folder, `library:/`, in Dolphin and every KDE file dialog: books, maps,
models, docsets and courses. See
[The library as a folder](../../../docs/kdos/04-programs/plasma-shell.md#the-library-as-a-folder).

## Flags

- `-D KDE_INSTALL_LIBEXECDIR=libexec` — puts `kdos-library-place` in `/usr/libexec/kdos`, the path its autostart entry names.

## Notes

- The worker writes nothing in the library. It reads each item where its program keeps it, so it must
  change when such a program moves its data.
- A data pack names its items in a launcher with `X-KDOS-Library-Kind` and `X-KDOS-Library-Path`. The
  launcher's name and icon win over what the worker found.
- An item's pack comes from its launcher, then from the pack manifest, then from the file lists of kpkg.
  The last is slow, so the result is kept in `~/.cache/kdos/library-owners` until the package database
  changes.
- KIO has no hook for a distribution to add a Places entry, so `kdos-library-place` adds it at the first
  login. `~/.config/kdos/library-place` records that, so an entry you remove stays away.
- A Piper voice is listed only with its `.onnx.json`; it does not speak without it.
- `KDOS_LIBRARY_ROOT` goes in front of every system path, for the tests.
