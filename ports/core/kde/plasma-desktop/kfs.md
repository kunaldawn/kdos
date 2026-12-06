## About

Plasma Desktop is the desktop shell package that [plasma-workspace](#port-plasma-workspace)'s
`plasmashell` loads: the folder-view desktop and panel containments, Kickoff and the other
launchers, the task manager, the pager, the emoji selector, the input-method panel, the device
automounter, and the System Settings modules for keyboard, mouse, touchpad, touchscreen, tablet,
game controllers, shortcuts, date and time, accessibility, activities, search, session start and
the splash screen. It also installs SDDM's Breeze login theme in `/usr/share/sddm/themes/breeze`
and KDE's default `kde-mimeapps.list`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compile none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON` — The File Search settings module is built only when
  [baloo](#port-baloo) is found, which upstream reports as recommended and does not require.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_SDL2=ON` — The Game Controller settings module is built only when
  SDL 2 is found; [sdl2-compat](#port-sdl2-compat) provides it over SDL 3.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON` — The Game Controller module lists devices through
  libudev from [eudev](#port-eudev), which upstream looks for quietly.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_XdgUserDir=ON` — The Paths settings module writes the Desktop,
  Documents and other folders to `~/.config/user-dirs.dirs`, the file
  [xdg-user-dirs](#port-xdg-user-dirs) creates at login, and names the defaults after
  xdg-user-dirs' own. Upstream looks for its `xdg-user-dir` program as a run-time dependency and
  only reports its absence.
- `-D CMAKE_DISABLE_FIND_PACKAGE_AccountsQt6=ON` — With
  `-D CMAKE_DISABLE_FIND_PACKAGE_KAccounts6=ON`: no OpenDesktop integration plugin, which signs in
  to the KDE Store through the accounts-sso stack. That stack,
  [libaccounts-qt](#port-libaccounts-qt) and
  [kaccounts-integration](#port-kaccounts-integration), is not in `depends`, and the plugin also
  needs signon's OAuth2 plugin at run time; refusing both keeps the package the same whichever of
  them the build root holds.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PackageKitQt6=ON` — No PackageKit integration, which the KRunner
  plugin installer uses to install a downloaded plugin's package. PackageKit is not a port.
- `-Wno-dev` — Silences CMake's warnings meant for the project's own developers.

## Patches

`sandbox-badge.patch` puts the sandbox a window's application runs in at the top of its Task
Manager tooltip's subtext: "In box: www" for a KDOS box, "Flatpak: <id>" for a Flatpak, "In sandbox:
<name>" for any other engine, per window in a grouped tooltip. It is QML only. It reads
libtaskmanager's `SandboxEngine` and `SandboxName` roles from
[plasma-workspace](#port-plasma-workspace)'s patch of the same name; a libtaskmanager without them
reads as empty and the tooltip draws no line. It is to be proposed upstream with it.

`screenreader-save.patch` makes the screen reader's kded module write the setting to `kaccessrc`
when it is switched over D-Bus with `setEnabled`, as its `toggle` (the Meta+Alt+S chord) already
does. KDOS has no systemd user manager, so the module keeps Orca's on-or-off in `kaccessrc` and
starts Orca at login only when the file says it is on; without the save, a switch that calls
`setEnabled`, such as the one on the Welcome tour's Accessibility page, is forgotten at the next
login.
It is to be offered upstream.

`lockscreen-clock.patch` gives the lock screen a clock of its own, `MonoClock.qml`: Breeze's clock
in the fixed-width face with tabular figures, as the KDOS login screen draws it, so the login
screen, the splash and the lock screen are one look. It is placed in the top 19% of the screen,
the band above the centred mark of the KDOS wallpapers (62% of the height tall, see
[kdos-wallpapers](#port-kdos-wallpapers)); stock Breeze centres the clock between the top and the
user list, which puts the date across the penguin's head. The date is left out when the time and
the date together do not fit the band, as on a screen 768 pixels tall. The time is drawn with
plain spaces: `en_US` and other locales put U+202F before AM or PM, JetBrains Mono has no glyph
for it, and the fallback face's line makes the time 203 pixels tall instead of 127 at 1080, which
leaves no room for the date. A wallpaper whose mark
changes size or place has to change this band with it. It is to be offered upstream.

`panel-opacity.patch` hides the Opacity group of Panel Settings when the Plasma style turns
adaptive transparency off, as the `kdos` style does. Plasma reports such a panel as Translucent
whatever the style draws, so the group would show a disabled "Translucent" over the opaque KDOS
panel.
It is to be offered upstream.

`layout-list-order.patch` makes the keyboard settings' Add Layout dialog list layouts from A to Z
by name, ignoring case, and the variants of the chosen layout in the XKB registry's order, the
layout itself first, until a search is entered; a search sorts both by match score, best first,
with equal scores kept in that order. Upstream sorts both lists by score alone; every score is 0
before a search, so the score gives no order, and the layout list opens at Wolof. The first row is
xkeyboard-config's "A user-defined custom Layout", which sorts before Albanian. It is to be
offered upstream.

`desktop-label-light.patch` gives the desktop's icon labels a backing under a light colour
scheme. Upstream draws a label on the desktop white with a black shadow whatever the scheme; on
the near-white wallpaper of a light accent such as `paper` the fill meets the ground at about 1:1
and only the shadow outlines it. When the Window colour set's background has an HSL lightness
above 0.5, a rounded black rectangle at 0.6 opacity is drawn behind the label's painted text,
`Kirigami.Units.smallSpacing` wider on each side, so the white label holds at least 4.5:1 over
any wallpaper, a photo included (about 5.7:1 over pure white). Under a dark scheme the label is
upstream's, shadow only. The test reads the backing's own Window theme and sets its opacity, 0
under a dark scheme, never its visibility, so the backing follows a scheme change at run time
(`kdos theme paper`, the Welcome tour's *Light: Paper*) without a plasmashell restart: libplasma's
Kirigami platform theme skips its colour sync while its item is invisible, so a backing the test
hid would keep the dark scheme's background and never show. Labels in a folder popup or a
folder-view widget are not on the root view and keep the scheme's text colour. It is to be
offered upstream.

`layouts-start-from-session.patch` fills the keyboard settings' layout list with the layouts the
session runs when *Configure layouts* is turned on over an empty list, so the first layout added
joins them rather than replacing them. An account whose `kxkbrc` names no layout has an empty list:
KDOS seeds no `kxkbrc` for a US account, because KWin reads `LayoutList` whatever `Use` says, and a
seeded list would pin the session and keep locale1's layout from reaching it. The layouts come from
KWin's `org.kde.keyboard` `/Layouts` `getLayoutsList`, which names no variant; the variants come
from `XKB_DEFAULT_VARIANT` when `XKB_DEFAULT_LAYOUT` names the same layouts, as `startplasma` sets
both from locale1 for such an account. Without KWin on the session bus the two variables alone
answer, and without either the list starts at `us`. The rows are added through the layout model,
so the page asks for Apply. It is to be offered upstream.

`lockscreen-osk-button.patch` shows the lock screen's **Virtual Keyboard** button only while KWin
has an input method and that input method draws a keyboard, which
[plasma-workspace](#port-plasma-workspace)'s `osk-draws-keyboard.patch` reports as
`KWinVirtualKeyboard.drawsKeyboard`. KDOS's input method is fcitx5, which draws only its candidate
panel, so upstream's button, shown whenever KWin has any input method, opens nothing; with Plasma
Keyboard chosen on System Settings → Keyboard → Virtual Keyboard it is shown and works. It is to be
offered upstream with the plasma-workspace half.

## Notes

Two of the settings modules talk to system services that this package does not provide. Date & Time
saves the time, the time zone and NTP through `org.freedesktop.timedate1`, which
[kdos-settingsd](#port-kdos-settingsd) serves; without that service on the system bus the module
shows its settings and cannot apply any.
The Users module, which edits accounts through [accountsservice](#port-accountsservice), is
plasma-workspace's.

The Tablet settings module, on by default, makes [libwacom](#port-libwacom) and
[wayland-protocols](#port-wayland-protocols) requirements of the configure, and the keyboard module
needs `xkeyboard-config`'s data directory, found through `pkg-config` from
[xkeyboard-config](#port-xkeyboard-config). [libX11](#port-libX11) is required: `kaccess`, the
accessibility daemon behind sticky and slow keys and the visual bell, is built only with it.

The input-method panel has backends for IBus and SCIM, each built when `pkg-config` finds the
library; neither is a port, and [fcitx5](#port-fcitx5) talks to the panel over D-Bus with no
backend of its own. The emoji selector draws with [noto-emoji](#port-noto-emoji), which upstream
only reports at configure time. [kactivitymanagerd](#port-kactivitymanagerd), which the activity
settings and the pager talk to, and [kpipewire](#port-kpipewire), whose QML module the task
manager's window thumbnails import, are in `depends` for run time.

`kaccess` installs a systemd user unit under `/usr/lib/systemd`, which the package lint refuses
(see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses));
`build.sh` removes the directory. Its XDG autostart entry, phase 0, is what starts it in a Plasma
session.
