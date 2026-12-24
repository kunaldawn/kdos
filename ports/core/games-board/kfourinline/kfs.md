## About

KFourInLine is four in a row. Players drop pieces into a seven-column board until one of them has
four in a line. You can play against a computer opponent at several strengths, or against another
person at the same screen or over the network.

The computer player is a program of its own, `kfourinlineproc`. The game drives it over its
standard input and output, the text channels every program has for reading and writing.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. KDOS packages are English-only, and that package-wide
  rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  `kdoctools_install()` still builds the handbook in every translated language, and kpkg's
  language rule removes `/usr/share/doc/HTML/<lang>/` from the package.
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Tells CMake not to look for 7-Zip, so the theme SVGs
  are compressed to SVGZ with gzip. SVG is a vector image format, and SVGZ is an SVG file
  compressed with gzip. Upstream's `cmake/InternalMacros.cmake` uses 7-Zip's `7zz` whenever it
  finds one and otherwise requires gzip. [7zip](#port-7zip) is built in an earlier phase, so
  without the switch the package would follow whatever the build root holds. gzip runs with `-n`,
  which writes no file name or time stamp into the SVGZ files.

## Notes

The game looks for `kfourinlineproc` first at `kwin4/kfourinlineproc` under its working directory
and then on `PATH`, the list of directories searched for programs. A game started from a directory
that holds such a file therefore runs that file as the computer player.

The connect dialog finds network games on the local network through KDNSSD from
[kdnssd](#port-kdnssd). KDNSSD talks to the avahi daemon of [avahi](#port-avahi) over D-Bus, the
message bus that programs on one machine use to talk to each other. The discovery traffic is mDNS,
UDP 5353, and it passes the shipped firewall.

A machine that hosts a game listens on TCP 7442, which the firewall's input chain drops until a
rule opens it (see
[The firewall](../../../../docs/kdos/03-architecture/security-model.md#the-firewall)). Joining a
game another machine hosts needs no rule.

The window's Wayland app_id is `org.kde.kfourinline`. An app_id is the name a window reports for
its application, and the task manager uses it to find the window's desktop entry, the file that
gives a program its menu name and icon. `KAboutData` builds that desktop file name from the
component name and its organisation domain, `kde.org`. The desktop entry's file has the same name,
and upstream's entry sets no `StartupWMClass`, so the task manager pairs the window with its entry
without a patch.
