## About

[QOwnNotes]{.idx} is a Qt 6 note-taking program. It keeps your notes as plain Markdown files in a
folder, and offers a live HTML preview, to-do lists, and optional synchronisation with a Nextcloud
or ownCloud server. Passwords for those servers are kept in the Secret Service, the desktop's
shared password store, through [libsecret](#port-libsecret).

## Flags

- `-D QON_QT6_BUILD=ON` — Builds against Qt 6. Upstream's default is Qt 5.
- `-D BUILD_WITH_SYSTEM_BOTAN=OFF` — Compiles the Botan crypto library from the copy under
  `libraries/botan`, which is upstream's default, rather than linking the system Botan 3 of
  [botan](#port-botan).
- `-D BUILD_WITH_LIBGIT2=OFF`, `-D BUILD_WITH_ASPELL=OFF` — Links neither libgit2 nor Aspell.
  Both are off by default upstream.
- `-D USE_QLITEHTML=ON` — Renders the preview with QLiteHtml, the litehtml engine compiled from
  `libraries/`. This is upstream's default with Qt 6.

## Patches

- `no-telemetry-no-update-check.patch` — returns at the start of every `MetricsService` call that sends a visit, an event or the heartbeat to the Piwik usage tracker, and makes `UpdateService::checkForUpdates` return unless the check is a manual one. Help, Check for updates still asks when the user chooses it.

## Notes

QtKeychain, FakeVim, litehtml, md4c and the rest under `libraries/` are compiled from those
copies. Apart from Botan, the build has no switch to take any of them from the system.

libsecret is looked up with no switch. Without it QtKeychain cannot reach the Secret Service, so
passwords could not be stored. After the configure step, `build.sh` checks `LIBSECRET_FOUND` in
`CMakeCache.txt`, the file where CMake records what it found, and stops the build if it is
missing.

The translations under `/usr/share/QOwnNotes/translations` are removed. English is the source text
of the interface.

`build.sh` replaces upstream's desktop entry. `setDesktopFileName` makes the Wayland app id
`PBE.QOwnNotes`, not upstream's `QOwnNotes`, and the new entry names it in `StartupWMClass`. The
app id is the name a window gives the desktop so that it can be matched to its entry.
