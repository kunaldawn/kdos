## About

fcitx5-configtool is the settings interface of [fcitx5](#port-fcitx5), the program that turns
keystrokes into text a keyboard cannot type directly. Its `kcm_fcitx5` is the **Input Method**
page of System Settings. On that page you choose which engines are active, their order, the
global keys and each addon's options.

The package also installs four programs:

- `fcitx5-config-qt`, the same settings as a standalone window that fcitx5's own "Configure"
  action opens;
- `kbd-layout-viewer5`, which draws a keyboard layout;
- `fcitx5-plasma-theme-generator`, which writes a fcitx5 classic-UI theme from the Plasma style;
- `fcitx5-migrator`, which imports Fcitx 4 settings.

The input method itself is started by KWin, which System Settings' Virtual Keyboard page points
at fcitx5 (see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods)).

## Flags

- `-D ENABLE_KCM=ON` — Builds the System Settings page. It needs Kirigami,
  [libplasma](#port-libplasma), [ksvg](#port-ksvg), [kcmutils](#port-kcmutils) and the other
  frameworks in `depends`. The configure step requires all of them once this option is on.
- `-D ENABLE_CONFIG_QT=ON` — Builds `fcitx5-config-qt`.
- `-D ENABLE_TEST=OFF` — Builds no tests.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DBusAddons=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6WindowSystem=ON`: makes the configure step stop when either
  library is missing. Upstream looks for them as optional, and `fcitx5-config-qt` is a
  single-instance application only when both are found. Otherwise a second start opens a second
  window.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Svg=ON` — Makes the configure step stop without Qt's SVG
  support, which upstream marks a run-time dependency that "May be used for show icons". Without
  [qt6-qtsvg](#port-qt6-qtsvg) the engine and layout icons in both interfaces are blank.

## Notes

The source is a `.tar.zst`, a tar archive compressed with Zstandard. `kpkg` copies it into the
work directory whole instead of unpacking it, so `build.sh` unpacks it, as the other fcitx5
recipes do.

The keyboard-layout code reads layout names from [xkeyboard-config](#port-xkeyboard-config)'s
rules files and draws a layout through [libxkbfile](#port-libxkbfile) and Xlib's XKB headers. That
code opens no X connection, but the configure step requires [libX11](#port-libX11) and libxkbfile
whatever is built.

`fcitx5-migrator` imports Fcitx 4's configuration, which never exists on KDOS. So `build.sh`
marks its desktop entry, the file that lists a program in the application menu, `NoDisplay=true`
with `desktop-file-edit` from [desktop-file-utils](#port-desktop-file-utils), and it is not a row
in the application menu. The Input Method page's own entry and `fcitx5-config-qt`'s are hidden
upstream, since System Settings and fcitx5 open them.

ECM, KDE's set of CMake helpers, warns at configure time that each `KDE_INSTALL_*` directory took
its value from the `GNUInstallDirs` one. The reason is that fcitx5's CMake package includes
`GNUInstallDirs` before `KDEInstallDirs` runs. The two agree under `/usr`, so the warnings change
nothing.
