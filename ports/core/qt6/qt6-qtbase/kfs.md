## About
[Qt 6]{.idx} is the toolkit of the desktop: Plasma, KDE's applications and KDOS's own desktop code
are written in it. This is its first module, and the others take their install paths from it. See
[How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built).

## Flags
- `-DQT_QPA_PLATFORMS="wayland;xcb"` — try Wayland first, then X11 under Xwayland.
- `-DINPUT_publicsuffix=qt` — use the list of domain suffixes in Qt's source; no port installs one.
- `-DFEATURE_reduce_relocations=OFF` — otherwise Qt's headers refuse every program not built with
  `-fPIC`.
- `-DFEATURE_xcb_sm=OFF` — no X session management, which is built whenever libSM is found.
- `-DFEATURE_system_libb2=OFF` — use the bundled BLAKE2, which is not a port.

## Patches
- `musl-lfs64.patch` — uses `stat`, `open` and the rest in place of the `*64` names musl hides.
- `musl-dns-resolver.patch` — uses `res_mkquery()` and `res_send()`, the resolver calls musl has.
- `no-source-tree.patch` — keeps the path of the build directory out of the installed CMake files.

## Notes
Move the whole Qt set together. Every module uses this port's private headers, which change between
releases. [qt6-qtwebengine](#port-qt6-qtwebengine) has its own version number.

The last check fails when an installed CMake file names `/var/cache/kpkg`, a path that later modules
would read and the target does not have.

The Help button of KDOS's settings pages depends on `openurl-local-file.patch`.
