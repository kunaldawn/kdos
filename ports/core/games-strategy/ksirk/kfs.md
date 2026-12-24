## About

KsirK is a world-domination strategy game in the style of Risk. The players can be human or
computer, on one machine or over the network. They take turns placing armies, invading
neighbouring countries and moving troops, and each player has their own mission.

Maps are skins, and the package carries a second program, `ksirkskineditor`, for drawing them.

KsirK is a Qt 6 and KDE Frameworks application built on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**What the configure step needs.** Configure is the step where CMake, the build tool, checks that
everything the program needs is installed. Here it requires two Qt modules:

- Qt Test, even with `BUILD_TESTING=OFF`. [qt6-qtbase](#port-qt6-qtbase) builds it.
- Qt 5 Compat, whose SAX reader (`QXmlSimpleReader`), a kind of XML parser, loads saved games.
  This module is [qt6-qt5compat](#port-qt6-qt5compat).

The game's sounds play through [qt6-qtmultimedia](#port-qt6-qtmultimedia). New skins are fetched
with [knewstuff](#port-knewstuff), and only when the player asks for them.

**Hosting a network game.** A network game runs over the `KGame` classes of libkdegames' private
library. It is hosted on TCP port 20000 by default. The firewall's rules for incoming traffic, the
input chain of `/etc/nftables.conf`, drop connections to that port. Hosting therefore needs a rule
accepting that port, in a file of its own under `/etc/nftables.d` (see
[The firewall](../../../../docs/kdos/03-architecture/security-model.md#the-firewall)).
Joining someone else's game is an outgoing connection and needs no rule.

**The handbook is still translated.** `KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the
call that installs the interface translations. `kdoctools_install()` still builds the handbook in
every translated language. The language rule of
[kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg), the KDOS package manager, then
removes `/usr/share/doc/HTML/<lang>/` from the package.

**The desktop entries.** A desktop entry is the `.desktop` file that puts a program in the
application menu. The two here are upstream's `org.kde.ksirk.desktop` and
`org.kde.ksirkskineditor.desktop`. A window's Wayland app id is the name it reports to the
desktop. `KAboutData` derives each one from its component name and the `apps.kde.org` home page,
which gives `org.kde.ksirk` and `org.kde.ksirkskineditor`. Each app id is its entry's file name,
so Plasma pairs the windows with the entries without a `StartupWMClass`.
