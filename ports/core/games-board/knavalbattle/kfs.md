## About

Naval Battle (`knavalbattle`) is KDE's Battleship. Each side places its ships on a hidden grid, and
the two take turns firing at the other's. You can play against the computer, or against a second
player over the network. It is a Qt 6 and KDE Frameworks application built on
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Makes CMake treat 7-Zip as not found, so gzip, never
  7-Zip, compresses the theme's SVG to SVGZ, the gzip-compressed form of an SVG image. Upstream
  takes 7-Zip whenever it finds one, and [7zip](#port-7zip) is in the build root from `41_system`
  on, so without the flag the tool would follow whatever happens to be installed. With 7-Zip
  refused, the build runs `gzip -9 -n`. Upstream then requires gzip, and the command stores no
  file name or time stamp in the output. [gzip](#port-gzip) is in `depends`.

## Notes

A network game is announced and found through DNS-SD, a way for programs to advertise and find
services on a network. [kdnssd](#port-kdnssd) does this over the Avahi daemon that
`/etc/init.d/45_avahi.sh` starts. Without it, you reach the other player by host name and port.

The player who hosts listens on TCP port 54321 by default. The input chain of `/etc/nftables.conf`,
the firewall rules for incoming traffic, drops that port. Hosting therefore needs a rule accepting
the port, in a file of its own under `/etc/nftables.d` (see
[The firewall](../../../../docs/kdos/03-architecture/security-model.md#the-firewall)).
Joining someone else's game is an outgoing connection and needs no rule.

The desktop entry, the file that lists the game in the application menu, claims the `kbattleship:`
URL scheme. A link of the form `kbattleship://host:port/` therefore opens a network game.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook, the game's manual, in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry is upstream's `org.kde.knavalbattle.desktop`. `KAboutData` derives the window's
Wayland app id, `org.kde.knavalbattle`, from the component name and the `apps.kde.org` home page.
The app id is the name a window gives the desktop to say which application it belongs to. Here it
is also the entry's file name, so Plasma pairs the window with the entry without a
`StartupWMClass`.
