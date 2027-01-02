## About

[QOwnNotes]{.idx} keeps notes as plain Markdown files in a folder, with a live preview, to-do lists
and optional synchronisation with a Nextcloud or ownCloud server.

## Flags

- `-D QON_QT6_BUILD=ON` — the default is Qt 5.

## Patches

- `no-telemetry-no-update-check.patch` — Sends nothing to upstream's usage tracker, and checks for updates only when you choose Help, Check for updates.

## Notes

- Without [libsecret](#port-libsecret) the program builds and cannot store a password. No switch
  requires it, so `build.sh` checks `LIBSECRET_FOUND` after configure.
- The libraries under `libraries/`, Botan among them, are compiled from the source's own copies.
  Only Botan has a switch for the system's.
- `build.sh` replaces upstream's desktop entry, because the window's app id is `PBE.QOwnNotes`.
