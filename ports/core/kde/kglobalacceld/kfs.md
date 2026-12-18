## About

kglobalacceld is the registry of global shortcuts, the key combinations that work whichever
window has the keyboard. It records:

- which component owns which key combination;
- the shortcuts every application registers through [kglobalaccel](#port-kglobalaccel);
- the actions desktop entries declare.

It is a library, `libKGlobalAccelD`, not a program of its own. [kwin](#port-kwin) links it and
uses it to serve `org.kde.kglobalaccel` on the session bus, the D-Bus message bus of one login
session. KWin matches every key press against the registry before a window sees the key. The
shortcuts are kept in `~/.config/kglobalshortcutsrc`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues. kpkg removes
  every non-English catalogue from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D qdbus_EXECUTABLE=/usr/bin/qdbus6` — Sets the command compiled into the shortcuts the
  library migrates from an old `khotkeysrc`. A D-Bus action in that file becomes a command line
  that runs `qdbus` with the action's service, path and method. Upstream takes the first of
  `qdbus`, `qdbus6` and `qdbus-qt6` on `PATH` at configure time, and falls back to a bare `qdbus`
  when none is there. The tree's [qt6-qttools](#port-qt6-qttools) installs the Qt 6 client as
  `/usr/bin/qdbus6` (the plain name is only in `/usr/lib/qt6/bin`). Naming the path keeps a
  migrated shortcut working whatever the build chroot's `PATH` holds.
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Notes

The install has no executable, no D-Bus activation file and no autostart entry, so nothing starts
the registry by itself. The shortcuts work while KWin runs and not before. The SDDM greeter, the
login screen, runs KWin with `--no-global-shortcuts`, so it has none.

The library is installed without the unversioned `libKGlobalAccelD.so` link that a
`-lKGlobalAccelD` on a linker command line would need. A consumer links it through the CMake
package `KGlobalAccelD`, whose target names the versioned file, as KWin does.
