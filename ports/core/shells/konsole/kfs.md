## About

Konsole is KDE's terminal emulator, the program that gives you a command line in a window. It is
the default terminal of the KDOS session. It offers:

- tabs and split views;
- profiles and colour schemes;
- bookmarks and search;
- an SSH manager and quick commands in side panels;
- sixel, iTerm2 and kitty inline pictures, three ways a program can draw an image inside the
  terminal.

Konsole also ships a KPart, a component that another KDE application can show inside its own
window. That KPart is the terminal panel inside [dolphin](#port-dolphin) and [kate](#port-kate).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D USE_DBUS=ON` — Builds Konsole's D-Bus interface. D-Bus is the message bus that desktop
  programs use to talk to each other. Through this interface `konsole` opens a new window or tab
  in the instance already running, and scripts drive sessions. This is upstream's default on
  Linux, which the recipe states by name.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure step fail unless it finds
  [kdoctools](#port-kdoctools). The handbook needs kdoctools, and upstream builds the handbook
  only when it finds it.
- `-D WITH_X11=ON` — Builds the code paths Konsole takes when it runs as an X11 client under
  Xwayland, the X server that KWin starts for programs with no Wayland path. They are its
  compositing check, window activation and placement through KX11Extras, and the `--display`,
  `--visual` and `--waitforwm` options. Upstream's default, stated by name; as a Wayland client
  Konsole skips them at run time.
- `-D WITH_LIBSSH=ON` — Reads `~/.ssh/config` through [libssh](#port-libssh). The SSH manager
  imports hosts from that file. Upstream's default, stated by name; it makes libssh a requirement.
- `-D WITH_KAPSULE=OFF` — Builds no Kapsule container integration. That integration needs
  libkapsule-qt, which is not a port. Upstream's default, stated by name.
- `-D ENABLE_PLUGIN_SSHMANAGER=ON`, `-D ENABLE_PLUGIN_QUICKCOMMANDS=ON` — Build the SSH manager
  and quick commands side panels. Upstream's defaults, stated by name.
- `-D INSTALL_ICONS=ON` — Installs Konsole's own application icons into hicolor, the icon theme
  every other theme falls back to. The `utilities-terminal` icon its desktop entry names then
  resolves whatever icon theme is chosen. Upstream's default is off.

## Notes

`kdoctools_install()` builds the handbook in every translated language the tarball carries, and
kpkg's language rule removes the translated ones from the package.

`kdoctools_install()` puts a translated manual page in a directory under `/usr/share/man` that is
not a `man<section>` one. The loop at the end of `build.sh` removes every such directory. Konsole
ships no manual page, so the loop finds nothing to remove.

Konsole is the default terminal of the session because KDOS's configuration names it: the
`TerminalApplication` and `TerminalService` keys in the shipped `kdeglobals`, and the KDOS
profiles in the shipped `konsolerc`. Both files are KDOS's configuration, not this package's.
