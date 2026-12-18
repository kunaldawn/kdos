## About

Spectacle is Plasma's tool for taking screenshots and recording the screen. It is the desktop's
capture tool: the Print key and its chords start it.

- A screenshot can take the whole desktop, one monitor, a window or a rectangular region.
- You can annotate the shot in place, with [kquickimageeditor](#port-kquickimageeditor).
- It can recognise the text in a shot, through [tesseract](#port-tesseract).
- It records video of a region, a screen or a window.

Under KWin, the window manager, a still picture comes through KWin's `org.kde.KWin.ScreenShot2`
D-Bus interface. D-Bus is the message bus that desktop programs use to call each other. A
recording comes through the `zkde_screencast_unstable_v1` protocol and a PipeWire stream, which
[kpipewire](#port-kpipewire) encodes to a file.

## Flags

- `-D WITH_X11=OFF` — Builds no XCB capture platform, the code that captures from an X11 display
  server. Spectacle uses it only in an X11 session, which KDOS does not have. Under KWin's
  Wayland session the KWin platform is chosen whatever this flag says, so the switch drops five
  XCB utility libraries from the build and nothing from what the program does.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes CMake require KDocTools, which builds
  the manual page `spectacle(1)` and the handbook and comes from [kdoctools](#port-kdoctools).
  Upstream looks for it as optional and skips both with only a CMake warning when it is missing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — Makes CMake require the Purpose framework,
  which provides the Share menu and comes from [purpose](#port-purpose). Upstream compiles the
  menu in only when the framework is found.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The install puts a systemd user unit, `app-org.kde.spectacle.service`, under `/usr/lib/systemd`.
A unit is a file that tells systemd how to start a program. `build.sh` removes the directory,
since KDOS has no systemd (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).

D-Bus activation, where the bus starts a program the first time something calls it, does not need
the unit. Both service files, `org.kde.spectacle.service` and `org.kde.Spectacle.service`, carry
`Exec=/usr/bin/spectacle --dbus` beside their `SystemdService=` line, and a bus daemon without
systemd activation runs the `Exec=` command.

The install links `/usr/share/kglobalaccel/org.kde.spectacle.desktop` to the application entry,
and the global shortcut daemon reads the entry's `X-KDE-Shortcuts` keys from it. KDOS's defaults,
`kglobalshortcutsrc` and `spectaclerc` under `/usr/share/kdos/xdg`, change part of upstream's
set. A KDOS session starts with these keys:

| Key | Action | Upstream's binding |
|---|---|---|
| Print | Start Spectacle, which takes the whole screen (`launchAction` in `spectaclerc`) | Same key; Spectacle's own launch action |
| Shift+Print, Meta+Shift+Print, Meta+Shift+S | A rectangular region | Shift+Print took the whole desktop; Meta+Shift+S started Spectacle |
| Meta+Print | The active window | Same |
| Meta+Ctrl+Print | The window under the pointer | Same |
| (none) | The whole-desktop shot as an action of its own (`FullScreenScreenShot=none`); Print's launch action takes the same shot | Shift+Print |
| Meta+Shift+R, Meta+R, Alt+Print | Start or stop recording a region | Alt+Print added by KDOS |
| Meta+Alt+R | Start or stop recording a screen | Same |
| Meta+Ctrl+R | Start or stop recording a window | Same |

When you change a shortcut in System Settings, it is written to your own
`~/.config/kglobalshortcutsrc` and overrides these.

KWin answers `ScreenShot2` only for a program that passes two tests. Its desktop entry names that
interface in `X-KDE-DBUS-Restricted-Interfaces`, and the entry's `Exec=` resolves to the caller's
executable. The entry names `/usr/bin/spectacle`, so a Spectacle run from any other path is
refused every capture.

Spectacle reads a QR code or barcode in a capture with [prison](#port-prison)'s `PrisonScanner`
library. The configure stops with "Prison built without required PrisonScanner component" when
prison was built without it. The prison port builds it over
[qt6-qtmultimedia](#port-qt6-qtmultimedia) and [zxing-cpp](#port-zxing-cpp).

Text recognition needs tesseract's pkg-config module at configure time, and there is no switch to
leave it out. The language list offers the trained data installed under `/usr/share/tessdata`.
[tessdata-eng](#port-tessdata-eng), which tesseract depends on, gives English.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, which installs the interface translations.
`kdoctools_install()` still builds the translated manual pages under `/usr/share/man/<lang>/` and
the translated handbooks, and kpkg's language rule removes both from the package.
