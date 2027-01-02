## About

Audacity records and edits audio on many tracks. This is Audacity 4, in Qt 6 on MuseScore's "muse"
framework.

## Flags

- `-D EXTDEPS_CACHE="$SRC/offline-deps"` — find the third-party sources in the tarball, not online.
- `-D EXTDEPS_OVERRIDE_ALL=SYSTEM` — use the ports for every library that has one.
- `-D EXTDEPS_OVERRIDE_UTFCPP=REBUILD`, `-D EXTDEPS_OVERRIDE_VST3SDK=REBUILD` — these two from the
  tarball; no port provides the VST3 SDK.
- `-D libid3tag_LIB_libid3tag=/usr/lib/libid3tag.so` — the lookup asks for `liblibid3tag.so`.
- `-D AU4_BUILD_MODE=release` — the default, `dev`, makes an "Audacity4Development".
- `-D AU_BUILD_CLOUD_AUDIOCOM=OFF`, and the update and usage ones — nothing that calls home.

## Patches

- `sqlite-helpers-cstdint.patch` — Includes `<cstdint>` where `int64_t` is used.
- `beats-formatter-pow10.patch` — Renames a local `pow10()`, which clashes with musl's.
- `vst-stub-include.patch` — Makes the VST stub include its own header; without VST the real one is not found.
- `wayland-platform.patch` — Does not force `QT_QPA_PLATFORM=xcb` and the GTK 3 theme, so that the window is a Wayland one.
- `muse-extensions-qml-no-unity.patch` — Compiles one module's files singly, because they do not compile merged.

## Notes

- Export `EXTDEPS_CACHE` as well. configure reads the `-D` form and the dependency builds read the
  variable.
- musl declares `stat64` and `off64_t` only with `-D_LARGEFILE64_SOURCE`, so keep it in `CXXFLAGS`.
- The engine patches sources with `git apply`, so [git](#port-git) is in `depends`.
- It reports a recording error without a microphone; see
  [Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#audacity-reports-a-recording-error-on-a-machine-with-no-microphone).
