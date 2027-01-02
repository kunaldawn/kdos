## About

KWin is the compositor and window manager of the Plasma desktop, and the login screen runs a second
copy of it. KDOS's patches confine boxed applications and add the CRT effect of Phosphor mode; see
[KWin](../../../../docs/kdos/04-programs/kwin.md).

## Flags

- `-D KWIN_BUILD_X11=ON` — Upstream's default; without it no X11 application opens.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_X11_XCB=ON` — Without it the configure passes and the link of
  `kwin_wayland` fails.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Libeis-1.0=ON` — Without [libei](#port-libei) the remote-desktop and
  input-capture portals have no input.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Python3=ON` — A Python script processes every effect, and a
  missing interpreter is only reported.

## Notes

- **No switch makes PipeWire or libevdev required**, so `build.sh` reads CMake's cache. Without them
  screencasts and game controllers are gone.
- **Apply `sandbox-badge.patch` after `sandbox-policy.patch`.** It needs the patches of the same name
  in [kdecoration](#port-kdecoration) and [breeze](#port-breeze).
- **KWin links whatever `libsystemd.pc` names, and no switch stops it.** KDOS has no such file. If
  [elogind](#port-elogind) ever installs one, elogind belongs in `depends`.
- **Keep `kdos_crt` built in.** KWin refuses an effect plugin built for another release, point
  releases included.
- **Keep [breeze](#port-breeze) and [aurorae](#port-aurorae) in `depends`.** KWin falls back to them
  when the chosen decoration does not load. The configure passes without them, and without
  [xwayland](#port-xwayland), [hwdata](#port-hwdata) and the QML modules the effects import:
  [qt6-qt5compat](#port-qt6-qt5compat), [milou](#port-milou), [kitemmodels](#port-kitemmodels) and
  [kquickcharts](#port-kquickcharts).
- **Read box profiles from `$HOME/.config`**, where `kdos-appbox` writes them, not `$XDG_CONFIG_HOME`.
- **kpkg keeps no file capability**, so `setcap` has no effect. Real-time priority comes from
  `/etc/security/limits.d`.
