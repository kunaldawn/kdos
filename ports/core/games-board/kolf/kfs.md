## About

Kolf is a miniature golf game. Its courses are sets of holes seen from above, with slopes, sand,
water, bridges and windmills. Up to ten players take turns, and an editor lets you make courses.
It is a Qt 6 and KDE Frameworks application built on [libkdegames](#port-libkdegames).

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

The ball physics is a copy of Box2D in `src/3rdparty`, compiled into the program. It is revision
141 of Box2D's tree, with `qreal` in place of its single-precision floats. There is no switch for
an outside Box2D, and the current library's interface is not the one this copy has.

Box2D's zlib licence sits in that directory, where kpkg's licence copy does not look. `build.sh`
therefore installs it as `/usr/share/licenses/kolf/Box2D-COPYING`. The rest of the program is GPL,
and the `tagaro` scene code is LGPL 2.0 only.

The desktop entry, the file that lists the game in the application menu, opens course and
saved-game files. Their types are `application/x-kourse` and `application/x-kolf`, two types the
KDE MIME definitions of [kcoreaddons](#port-kcoreaddons) declare.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook, the game's manual, in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry is upstream's `org.kde.kolf.desktop`. `KAboutData` derives the window's Wayland
app id, `org.kde.kolf`, from the component name and the `apps.kde.org` home page. The app id is the
name a window gives the desktop to say which application it belongs to. Here it is also the entry's
file name, so Plasma pairs the window with the entry without a `StartupWMClass`.
