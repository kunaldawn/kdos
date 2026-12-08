## About

Plasma Desktop holds the parts of the Plasma desktop that you see and click: the desktop, the
panel and the widgets on it. The shell program itself, `plasmashell`, comes from
[plasma-workspace](#port-plasma-workspace); this is the desktop shell package it loads.

The package holds:

- the folder-view desktop and the panel containments (a containment is the surface that holds
  widgets);
- Kickoff and the other launchers, the task manager and the pager;
- the emoji selector, the input-method panel and the device automounter;
- the System Settings modules for keyboard, mouse, touchpad, touchscreen, tablet, game
  controllers, shortcuts, date and time, accessibility, activities, search, session start and the
  splash screen.

It also installs SDDM's Breeze login theme in `/usr/share/sddm/themes/breeze` and KDE's default
`kde-mimeapps.list`, the file that says which application opens which type of file.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the interface translation catalogues in `po/`,
  the files that hold the interface text in other languages. kpkg, the KDOS package manager,
  removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON` — Makes the configure stop when
  [baloo](#port-baloo) is missing. The File Search settings module is built only when baloo is
  found, and upstream reports baloo as recommended and does not require it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_SDL2=ON` — Makes the configure stop when SDL 2 is missing. The
  Game Controller settings module is built only when SDL 2 is found;
  [sdl2-compat](#port-sdl2-compat) provides it over SDL 3.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON` — Makes the configure stop when libudev is missing. The
  Game Controller module lists devices through libudev from [eudev](#port-eudev), which upstream
  looks for as optional.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_XdgUserDir=ON` — Makes the configure stop when the `xdg-user-dir`
  program is missing. Upstream looks for it as a run-time dependency and only reports its absence.
  The Paths settings module writes the Desktop, Documents and other folders to
  `~/.config/user-dirs.dirs`, the file [xdg-user-dirs](#port-xdg-user-dirs) creates at login, and
  names the defaults after xdg-user-dirs' own.
- `-D CMAKE_DISABLE_FIND_PACKAGE_AccountsQt6=ON` — With
  `-D CMAKE_DISABLE_FIND_PACKAGE_KAccounts6=ON`, tells the configure to act as though neither
  library is there, so no OpenDesktop integration plugin is built. That plugin signs in to the KDE
  Store through the accounts-sso stack, which is [libaccounts-qt](#port-libaccounts-qt) and
  [kaccounts-integration](#port-kaccounts-integration). The stack is not in `depends`, the
  recipe's list of the ports it needs, and the plugin also needs signon's OAuth2 plugin at run
  time. Refusing both keeps the package the same whichever of them the build root holds.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PackageKitQt6=ON` — Builds no PackageKit integration. The KRunner
  plugin installer uses PackageKit to install a downloaded plugin's package, and PackageKit is not
  a port.
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Patches

`sandbox-badge.patch` shows which sandbox a window's application runs in. A sandbox is a
restricted environment that keeps an application apart from the rest of the system. The patch
puts it at the top of the subtext of the window's Task Manager tooltip: "In box: www" for a KDOS
box, "Flatpak: <id>" for a Flatpak, "In sandbox: <name>" for any other engine. A grouped tooltip
shows it per window. The patch is QML only. It reads libtaskmanager's `SandboxEngine` and
`SandboxName` roles, which [plasma-workspace](#port-plasma-workspace)'s patch of the same name
adds. A libtaskmanager without them reads as empty, and the tooltip draws no line. It is to be
proposed upstream with it.

`screenreader-save.patch` makes the screen reader setting survive a login however it is switched.
The screen reader's kded module is a small plugin the KDE daemon loads in the session. Its
`toggle` (the Meta+Alt+S chord) already writes the setting to `kaccessrc`. The patch makes the
module write it too when it is switched over D-Bus with `setEnabled`. KDOS has no systemd user
manager, so the module keeps Orca's on-or-off in `kaccessrc` and starts Orca at login only when
the file says it is on. Without the save, a switch that calls `setEnabled`, such as the one on
the Welcome tour's Accessibility page, is forgotten at the next login.
It is to be offered upstream.

`lockscreen-clock.patch` gives the lock screen a clock of its own, `MonoClock.qml`. It is Breeze's
clock in the fixed-width face with tabular figures (digits that all have the same width), as the
KDOS login screen draws it, so the login screen, the splash and the lock screen are one look. The
clock is placed in the top 19% of the screen. That is the band above the centred mark of the KDOS
wallpapers, which is 62% of the height tall (see [kdos-wallpapers](#port-kdos-wallpapers)). Stock
Breeze centres the clock between the top and the user list, which puts the date across the
penguin's head. The date is left out when the time and the date together do not fit the band, as
on a screen 768 pixels tall. The time is drawn with plain spaces. `en_US` and other locales put
U+202F before AM or PM, and JetBrains Mono has no glyph for that character. The line of the
fallback face then makes the time 203 pixels tall instead of 127 at 1080, which leaves no room for
the date. A wallpaper whose mark changes size or place has to change this band with it. It is to
be offered upstream.

`panel-opacity.patch` hides the Opacity group of Panel Settings when the Plasma style turns
adaptive transparency off, as the `kdos` style does. Plasma reports such a panel as Translucent
whatever the style draws, so the group would show a disabled "Translucent" over the opaque KDOS
panel.
It is to be offered upstream.

`layout-list-order.patch` changes the order of the two lists in the keyboard settings' Add Layout
dialog. Until a search is entered, the layouts are listed from A to Z by name, ignoring case, and
the variants of the chosen layout are listed in the XKB registry's order, the layout itself first.
A search sorts both by match score, best first, with equal scores kept in that order. Upstream
sorts both lists by score alone. Every score is 0 before a search, so the score gives no order,
and the layout list opens at Wolof. With the patch the first row is xkeyboard-config's "A
user-defined custom Layout", which sorts before Albanian. It is to be offered upstream.

`desktop-label-light.patch` gives the desktop's icon labels a backing under a light colour
scheme. Upstream draws a label on the desktop white with a black shadow whatever the scheme. On
the near-white wallpaper of a light accent such as `paper`, the white fill meets the ground at a
contrast of about 1:1, and only the shadow outlines it. The patch tests the background of the
Window colour set. When its HSL lightness is above 0.5, a rounded black rectangle at 0.6 opacity
is drawn behind the label's painted text, `Kirigami.Units.smallSpacing` wider on each side. The
white label then holds a contrast of at least 4.5:1 over any wallpaper, a photo included (about
5.7:1 over pure white). Under a dark scheme the label is upstream's, shadow only. The test reads
the backing's own Window theme and sets the backing's opacity, 0 under a dark scheme, never its
visibility. That way the backing follows a scheme change at run time (`kdos theme paper`, the
Welcome tour's *Light: Paper*) without a plasmashell restart. The reason is that libplasma's
Kirigami platform theme skips its colour sync while its item is invisible, so a backing the test
hid would keep the dark scheme's background and never show. Labels in a folder popup or a
folder-view widget are not on the root view and keep the scheme's text colour. It is to be
offered upstream.

`layouts-start-from-session.patch` fills the keyboard settings' layout list with the layouts the
session runs when *Configure layouts* is turned on over an empty list. The first layout added then
joins them rather than replacing them. An account whose `kxkbrc` names no layout has an empty
list. KDOS seeds no `kxkbrc` for a US account, because KWin reads `LayoutList` whatever `Use`
says, and a seeded list would pin the session and keep locale1's layout from reaching it. The
layouts come from KWin's `org.kde.keyboard` `/Layouts` `getLayoutsList`, which names no variant.
The variants come from `XKB_DEFAULT_VARIANT` when `XKB_DEFAULT_LAYOUT` names the same layouts, as
`startplasma` sets both from locale1 for such an account. Without KWin on the session bus the two
variables alone answer, and without either the list starts at `us`. The rows are added through
the layout model, so the page asks for Apply. It is to be offered upstream.

`lockscreen-osk-button.patch` shows the lock screen's **Virtual Keyboard** button only while KWin
has an input method and that input method draws a keyboard. An input method is the program that
turns key presses or touches into text. Whether it draws a keyboard is what
[plasma-workspace](#port-plasma-workspace)'s `osk-draws-keyboard.patch` reports as
`KWinVirtualKeyboard.drawsKeyboard`. KDOS's input method is fcitx5, which draws only its candidate
panel. Upstream's button is shown whenever KWin has any input method, so on KDOS it opens nothing.
With Plasma Keyboard chosen on System Settings → Keyboard → Virtual Keyboard, the button is shown
and works. It is to be offered upstream with the plasma-workspace half.

## Notes

Two of the settings modules talk to system services that this package does not provide.

- Date & Time saves the time, the time zone and NTP through `org.freedesktop.timedate1`, a D-Bus
  service that [kdos-settingsd](#port-kdos-settingsd) serves. Without that service on the system
  bus the module shows its settings and cannot apply any.
- The Users module, which edits accounts through [accountsservice](#port-accountsservice), is
  plasma-workspace's.

Some parts of the package add requirements to the configure, the step where CMake inspects the
system before anything is compiled:

- The Tablet settings module is on by default. It makes [libwacom](#port-libwacom) and
  [wayland-protocols](#port-wayland-protocols) requirements of the configure.
- The keyboard module needs `xkeyboard-config`'s data directory, which is found through
  `pkg-config` from [xkeyboard-config](#port-xkeyboard-config).
- [libX11](#port-libX11) is required: `kaccess`, the accessibility daemon behind sticky and slow
  keys and the visual bell, is built only with it.

The input-method panel has backends for IBus and SCIM, each built when `pkg-config` finds the
library. Neither is a port. [fcitx5](#port-fcitx5) talks to the panel over D-Bus with no backend
of its own.

The emoji selector draws with [noto-emoji](#port-noto-emoji), which upstream only reports at
configure time. Two more ports are in `depends` for run time:
[kactivitymanagerd](#port-kactivitymanagerd), which the activity settings and the pager talk to,
and [kpipewire](#port-kpipewire), whose QML module the task manager's window thumbnails import.

`kaccess` installs a systemd user unit under `/usr/lib/systemd`. The package lint, a set of
checks on the files a build installed, refuses that path (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)),
so `build.sh` removes the directory. What starts `kaccess` in a Plasma session is its XDG
autostart entry, phase 0.
