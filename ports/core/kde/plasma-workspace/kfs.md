## About

Plasma Workspace is a package of the KDE Plasma desktop. Most of what a Plasma session is comes
from it:

- `plasmashell`, which draws the desktop, the panels and their applets (the small widgets a panel
  holds);
- `startplasma-wayland`, `plasma_session` and `ksmserver`, which start the session and end it;
- KRunner, the search-and-run launcher;
- the notification server;
- Klipper, the clipboard manager;
- the logout screen;
- KSplash, the splash screen;
- `xembedsniproxy` for X11 tray icons;
- the System Settings modules for colours, fonts, cursors, icons, the global theme, notifications,
  Region & Language, users, autostart and default applications.

It also installs libraries: `libkworkspace`, `libtaskmanager`, `libnotificationmanager` and
`libklookandfeel`. These are what [plasma-desktop](#port-plasma-desktop),
[powerdevil](#port-powerdevil) and the other session modules link.

It runs under [kwin](#port-kwin), the compositor (the program that puts the windows on the
screen). It needs [kscreenlocker](#port-kscreenlocker): the configure step (the `cmake` run that
checks what the build needs) reads that package's D-Bus interface definitions. D-Bus is the message
bus that desktop programs use to call each other.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compile none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D WITH_X11=ON` — Build the X11 parts. X11 is the older display system, and Xwayland is the X
  server that lets an X11 program run in a Wayland session. These parts serve Xwayland clients:
  `gmenu-dbusmenu-proxy`, which hands an X11 GTK program's menu bar to the global menu applet;
  Klipper's X11 clipboard; and the Fonts settings module. `xembedsniproxy`, which puts an X11
  program's tray icon in the system tray, is added outside the switch. It links `libXtst`, though,
  and the configure step looks for the X libraries only with the switch on. KDOS also needs the
  switch for another reason: `ksmserver`, the session manager every Plasma session runs, is built
  only with it, so turning it off leaves no session to start. The switch links the X client
  libraries in `depends` and starts no X server.
- `-D WITH_X11_SESSION=OFF` — Install no X11 session. The 6.8.4 build declares the option and reads
  it nowhere, so it changes nothing in this release. KDOS passes it as a guard: if a release reads
  the option again, it cannot put a `startplasma-x11` and an `xsessions` entry on the system, which
  has no X server.
- `-D INSTALL_SDDM_WAYLAND_SESSION=ON` — Install `/usr/lib/sddm/sddm.conf.d/plasma-wayland.conf`.
  This file makes [sddm](#port-sddm), the login manager, run its greeter (the login screen) on
  `kwin_wayland` instead of an X server. Upstream leaves it off and calls the Wayland greeter a
  beta. A system without an X server has no other greeter.
- `-D GLIBC_LOCALE_GEN=OFF` — Build no `localegenhelper`. A locale is a named set of language and
  regional formats. A polkit helper is a small program that runs with administrator rights once
  polkit, the desktop's permission service, allows the request. `localegenhelper` is the polkit
  helper that the Region & Language module runs to add a locale to `/etc/locale.gen` and run
  `locale-gen`. musl, the C library KDOS uses, has neither; its locales are the files
  [musl-locales](#port-musl-locales) installs. Without the switch the module offers an action that
  fails, and the configure step requires polkit-qt6 for it.
- `-D GLIBC_LOCALE=OFF` — Offer every locale that Qt's CLDR data carries in the Region & Language
  module's format lists. CLDR is the Unicode project's collection of regional formats. With the
  option on, `localelistmodel.cpp` keeps only the locales that have a definition file in the
  module's locale directory. On KDOS those are the seventeen that musl-locales installs, with no
  Japanese, Chinese, Korean, Arabic, Hebrew, Polish, Turkish or Greek. That directory holds no `C`
  file either, so the filter drops the C locale, and the row the model labels "ISO C Standard" by
  position becomes `cs_CZ`. Listing them all works: a KDE program formats from Qt's CLDR data and
  the `LC_*` names in `plasma-localerc`, and musl accepts any locale name, so every listed region's
  formats apply. The option changes two more things. With it off, the Language page writes the
  selected language as a `<locale>.UTF-8` name instead of matching it to a definition file, and the
  module hands AccountsService no definition-file name for the languages.
- `-D BUILD_GEOTIMEZONED=OFF` — Build no `geotimezoned`. This is a kded module, one of the small
  plugins that KDE's background daemon loads. Once started from Background Services, it sends the
  machine's public address to `geoip.kde.org` whenever the primary network connection changes, and
  sets the system time zone to the answer through `org.freedesktop.timedate1`. The option is on by
  default on Linux, and the module is the only part of the package that asks a web service for
  anything on its own (see
  [Offline by construction](../../../../docs/kdos/01-philosophy/principles.md#offline-by-construction)).
  With the option off, the configure step does not require NetworkManagerQt.
- `-D BUILD_CAMERAINDICATOR=ON` — Build the camera indicator applet, which shows in the system tray
  while an application is reading a camera. Upstream builds it only when a quiet `pkg-config`
  search finds libpipewire, and only the applet's tests link that library. The applet itself is
  QML (Qt's interface language) over the `org.kde.pipewire.monitor` module from
  [kpipewire](#port-kpipewire). The switch builds it whatever the build root holds.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_AccountsService=ON` — Stop the configure step if AccountsService
  is not found. A `CMAKE_REQUIRE_FIND_PACKAGE_<name>` switch turns an optional package into a
  required one. The Users settings module edits accounts through `accounts-daemon` from
  [accountsservice](#port-accountsservice) and reads its `accountsservice.pc`. Upstream treats it
  as a run-time package and only reports its absence.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_AppStreamQt=ON` — Require AppStreamQt, from
  [appstream](#port-appstream). It is what lets KRunner offer software that is not installed and
  open it in [discover](#port-discover), and what gives the entries of Kickoff, the application
  menu, their "Uninstall or Manage Add-Ons" action. Upstream builds both without it and says
  nothing. `appstream` must be built with its Qt library, or the configure step stops here.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Fontconfig=ON` — Require [fontconfig](#port-fontconfig). It goes
  with `-D CMAKE_REQUIRE_FIND_PACKAGE_Freetype=ON`, which requires [freetype2](#port-freetype2).
  Both are optional upstream, and without them the font installer and the Fonts settings module
  are not built.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KExiv2Qt6=ON` — Require [libkexiv2](#port-libkexiv2). The image
  wallpaper's chooser shows a picture's title and author, which it reads from the picture's Exif
  tags through this library. Upstream uses it only when it is found.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON` — Require [baloo](#port-baloo). The file search
  runner, KRunner's search of indexed files, is built only when it is found.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Require [kdoctools](#port-kdoctools), which
  builds the handbooks. Upstream looks for it as an optional component.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — Build without KUserFeedback. A
  `CMAKE_DISABLE_FIND_PACKAGE_<name>` switch makes the configure step treat a package as not found.
  KUserFeedback would add the telemetry settings module and plasmashell's usage reporting. It is
  not a port; refusing it means a stray copy in the build root cannot be picked up.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PackageKitQt6=ON` — Build without PackageKit integration. Region &
  Language uses it to install language packages, and the session uses it for offline updates.
  PackageKit is not a port, and KDOS installs software through its own package manager.
- `-Wno-dev` — Silences CMake's warnings meant for the project's own developers.

## Patches

`locales.patch` points the Region & Language module's locale search at
`/usr/share/i18n/locales/musl`, where [musl-locales](#port-musl-locales) installs its definition
files. The module's `GlibcLocaleConstructor` scans that directory every time the module starts,
whatever `GLIBC_LOCALE` says. Upstream reads `/usr/share/i18n/locales` and has no option for the
directory. There the scan finds the `musl/` subdirectory and no file, and the module shows a red
error that it could not find the system's locales. Chimera Linux carries the same one-line change
(cports `main/plasma-workspace/patches/locales.patch`).

`region-no-generation.patch` makes an Apply in Region & Language end on the blue "Changes will
take effect the next time you log in" message alone. With `GLIBC_LOCALE_GEN=OFF` the module's
generator is `LocaleGeneratorBase`. Its only answer to a save is the signal
`userHasToGenerateManually`, with a fixed text telling the user to install fonts and generate
locales from the distribution's manual. Upstream's `kcmregionandlang.cpp` counts that signal as
success for this generator, but it also shows the text as a red error. Beside it stays a "don't
turn off the computer" warning, raised before the call, that nothing takes down. The patch
connects the signal, for `LocaleGeneratorBase`, to `saveToConfigFile` and `takeEffectNextTime`
only, and `save()` raises the warning only for a generator that generates. musl needs no
generation step: it takes any locale name. It is to be offered upstream.

`kdos-bootctl-entry.patch` is KDOS's own. The logout screen names the boot entry the next restart
switches to. It looks the entry's title up in the output of `bootctl list --json=short`. KDOS has
no `bootctl`, so the patch runs `kdos-bootctl` from [kdos-tools](#port-kdos-tools) instead, whose
`list --json=short` prints the A/B [slots](../../../../docs/kdos/06-reference/glossary.md#slot) in
the same JSON shape. Without the patch the screen shows no entry. See
[Counting and confirming](../../../../docs/kdos/03-architecture/boot-and-init.md#counting-and-confirming).

`sandbox-badge.patch` adds two task roles, `SandboxEngine` and `SandboxName`. A role is a named
piece of data the task model holds for each task. The two go at the end of
`AbstractTasksModel::AdditionalRoles`, so no existing role value moves. Their values come from the
task's desktop entry. For an entry that has `X-Flatpak` they are `org.flatpak` and the application
id. For an entry that has `X-KDOS-Box` they are `io.kdos.appbox` and the box; every launcher that
`kdos-appbox genlaunchers` writes carries that key.

The Task Manager's tooltip reads them ([plasma-desktop](#port-plasma-desktop)'s patch of the same
name). They say where an entry launches, not what a running window is; the title-bar glyph, read
from the compositor's security context, is the authority on that. It is to be offered upstream with
the KWin, KDecoration and Breeze halves.

`notifications-group-expander.patch` makes a notification group in the history hide its oldest
entries and always offer the "Show %1 More" and "Show Fewer" button for them, with the count it
hides. This matters on KDOS because every KDOS Tools notification is in one group: `kdos`,
`kdos-notice` and `kdos-runner` send `x-kde-appname` and no `desktop-entry`. The patch changes four
files.

The history model in `applets/notifications/main.qml` sets `expandUnread: false`. Upstream sets
it true. `NotificationGroupCollapsingProxyModel::filterAcceptsRow` then keeps every unread child
newer than `lastRead` as well as the newest `groupLimit` (two), so a collapsed group hides an entry
from its middle, and which one depends on what has been read. With it false, a collapsed group
shows its newest two and hides exactly the older ones.

The button's count is `GroupChildrenCountRole` less `ExpandedGroupChildrenCountRole`. Both are read
on the group's last visible row, and the delegate (the QML item that draws one row) reads each
again only when the model announces it. The patch re-announces both to every child row of a group
when a row joins or leaves it, in two files.

The first is `libnotificationmanager/notificationgroupingproxymodel.cpp`. It announces
`GroupChildrenCountRole`, the group's size, on all of a group's children when `tryToGroup` adds
one. Upstream announces it on all remaining children when one is removed and on none when a row
joins, so without the patch the rows already shown keep the old size.

The second is `libnotificationmanager/notificationgroupcollapsingproxymodel.cpp`. It re-announces
`ExpandedGroupChildrenCountRole`, the proxy's row count under the group, and `IsGroupExpandedRole`
after a source row is inserted or removed and after a `ReadRole` change.

Without either, a group of four shows three rows and no button, or a group of eight offers "Show 4
More" when five are hidden, and an entry is never reachable.

`applets/notifications/FullRepresentation.qml` draws the button on the row followed by a top-level
row or by none. Upstream draws it on the row whose `ListView.nextSection` differs from its section,
and the section is the sender's desktop entry. A sender that names no desktop entry has an empty
section, and `nextSection` is empty past the list's last row. So a group of such a sender at the
bottom of the history, or followed by another one, draws no button. The patched code reads the
next row from the model, which QML does not track. The list therefore keeps a revision that the
model's layout change, move, insertion, removal and reset signals bump, and the binding reads it.
Without it a group re-sorted in place would leave the button on a row that is not its last.

It is to be offered upstream.

`appstream-runner-name-match.patch` changes the Software Center runner in
`runners/appstream/appstreamrunner.cpp`, which gives KRunner and Kickoff their "Get …" results.
With the patch the runner offers an application that is not installed only when every word of the
query, case-folded, occurs in its name, id, package name or one of its keywords. AppStream's search
also matches summaries and descriptions. Over the thousands of components of Debian's DEP-11
catalogue such a hit answers almost any query, arithmetic included: without the patch `12*7` offers
Debian applications whose description holds the characters. The patch's rule is the one Discover's
own search follows (see [Discover](../../../../docs/kdos/04-programs/discover.md)).

The same patch narrows the runner's other gate. The runner offers nothing when an installed
application or command is named exactly what was typed, case-insensitively, rather than on any
`exec://` match another runner found. An application counts when a match's text is the query (the
services runner's KCalc for `kcalc`). A command counts when the file name of a match's command, the
first argument after `exec://`, is the query's first word (the shell runner's "Run gimp" for
`gimp`, "Run htop" for `htop`, whose text is never the query).

The services runner gives each application it matches an `exec://` id, its fuzzy matches included,
so under the unpatched gate `galculator` finds KCalc and no "Get galculator…" row appears. It is to
be offered upstream.

`appstream-runner-icon.patch` gives each "Get …" result of the Software Center runner an icon
it can draw. Upstream's `componentIcon()` adds a component's cached or local icon file whether or
not it exists, and tries a stock name, with `QIcon::fromTheme`, only while no file was added.
[debian-dep11](#port-debian-dep11) installs no icon files. So without the patch a Debian
application such as galculator gets a QIcon that is not null and draws nothing, an empty slot, and
one whose stock name Breeze lacks, such as xdrawchem, gets a placeholder.

The patch adds a file only when it exists, and takes the first stock name `QIcon::hasThemeIcon()`
knows. With neither, it takes the icon of the component's first main desktop-entry category, from
the table [kdos-discover](#port-kdos-discover)'s backend files a Debian application by
(`applications-utilities` for Utility, `applications-science` for Science, `kcolorchooser` for
Graphics). Only after that does it take `package-x-generic`. KRunner and Discover then show one
icon for a Debian application. It is to be offered upstream.

`desktop-view-title.patch` titles each desktop window with the shell package's name alone,
"Desktop". That is the title `shell/desktopview.cpp` already gives the view before it follows a
screen. Upstream's `DesktopView::setScreenToFollow()` appends `@` and a `QDebug` dump of the
screen's geometry. A screen reader takes the window title for the desktop's name, so Orca says
"Desktop @ QRect(0,0 1920x1080)" each time focus returns to the desktop; a Qt debug string is no
name. The screen a view follows stays readable from `screenToFollow()`, and nothing on KDOS matches
on the title. It is to be offered upstream.

`timezone-selector-width.patch` sizes the floating toolbar under the time-zone map, in
`components/timezoneselector/TimezoneSelector.qml`, to its row and its padding. Upstream sets the
toolbar's width to the row's implicit width (the width an item asks for by itself), so the row is
laid out that width less the toolbar's left and right padding. The two combo boxes do not shrink
below their implicit width, and the time-zone box overhangs the panel's right edge in
plasma-setup's Time and Date page and wherever else the selector is used. The patch drops the width
binding, so the toolbar takes its implicit width, and keeps the height binding. It also gives the
time-zone box the right margin the region box already has, so the row's two ends are the same
distance from the panel's edges with and without the time-zone box shown. It is to be offered
upstream.

`kcm-colors-accent-names.patch` gives each accent colour swatch on the Colors settings page, in
`kcms/colors/ui/AccentColorUI.qml`, a spoken name. The swatches are radio buttons with no text,
built from a model of ten bare hex strings, and the colour-picker button beside them carries only
its icon. So Orca, the screen reader, reads each swatch as "not selected radio button" and the
picker as an unnamed button. The patch adds a list of ten translated colour names in model order
(Pink, Red, Orange, Yellow, Green, Teal, Blue, Purple, Violet, Gray) and sets each swatch's
accessible name and tooltip from it. The custom-colour indicator is named "Custom accent color" and
the picker "Choose a custom accent color…", which is also its tooltip. It adds no colour. It is to
be offered upstream as a merge request against plasma/plasma-workspace.

`region-rows.patch` makes the Region & Language page, in
`kcms/region_language/optionsmodel.cpp`, read each row's setting from the row's own entry rather
than from its number. The row list holds Address, Name Style and Phone Numbers only where the C
library defines `LC_ADDRESS`, which musl does not. So on KDOS every row after Paper Size is three
places earlier than its `SettingType`. Without the patch Data and Storage Sizes, row 6, is taken
for Address, whose case is compiled out: it shows no example, and changing it signals a row that
does not exist. With the patch Data and Storage Sizes is always the last row, and its subtitle is
empty rather than unreachable. It is to be offered upstream.

`timezone-no-region.patch` lets the time-zone selector, in
`components/timezoneselector/TimezoneSelector.qml`, take a zone with no `/`, such as `UTC`. A live
medium runs in such a zone, and so does an install that kept the default. Upstream splits every id
at its first slash, so `UTC` becomes the region `UT` and the location box is handed a region the
table does not have; the next line throws a `TypeError` in the desktop and the mobile layout. With
the patch a zone with no slash is a region with no location, and an unknown region gives the
location box an empty list. It is to be offered upstream.

`osk-draws-keyboard.patch` adds a property, `drawsKeyboard`, to the `KWinVirtualKeyboard` singleton
of `org.kde.plasma.workspace.keyboardlayout`, in `components/keyboardlayout/virtualkeyboard.cpp`.
It is read once from `kwinrc`'s `[Wayland] InputMethod`. It is false when that desktop entry's
program is fcitx5, which draws only a candidate panel, and true for any other input method or
none. The upstream singleton says only whether KWin has an input method, so a Virtual Keyboard
button shown on that alone does nothing under fcitx5.
[plasma-desktop](#port-plasma-desktop)'s `lockscreen-osk-button.patch` hides the lock screen's
button by the new property. The module links `KF6::ConfigCore` for the read. It is to be offered
upstream with the plasma-desktop half.

## Notes

`build.sh` builds the two generated headers `shell/qwayland-plasma-shell.h` and
`shell/wayland-plasma-shell-client-protocol.h` before the rest of the tree. They are generated for
the `plasmashell_osd` target and included by `plasmashell`'s own sources, and the build records no
dependency between the two. A parallel build can therefore compile `plasmashell` first and stop on
a missing header
([plasma-workspace#132](https://invent.kde.org/plasma/plasma-workspace/-/issues/132)). Alpine Linux
builds the same two targets first.

The install puts the session's systemd user units, the files that tell systemd which services to
run for a user, under `/usr/lib/systemd`. The package lint refuses that directory (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)),
so `build.sh` removes it. Without the units the session takes upstream's classic path:
`startplasma-wayland` runs `plasma_session`, which starts `ksmserver`, `kded6` and the XDG
autostart entries, plasmashell's among them. With `startkderc`'s `[General] systemdBoot` unset,
`startplasma-wayland` first asks the session bus whether systemd's `plasma-workspace.target`
exists, and takes the classic path when the call fails. KDOS ships
`/usr/share/kdos/xdg/startkderc` with `systemdBoot=false`, outside this package, so the question is
never asked.

`build.sh` deletes the kded module `oom_notifier` and its `oom_notifier.notifyrc`. The module tells
the user about an application the kernel killed for memory. It learns of one by watching systemd's
`org.freedesktop.systemd1` scopes, which do not exist on KDOS, so it would load in every session
and never fire. The build has no switch for it, which is why the files are deleted after the
install. [kdos-oomd](#port-kdos-oomd) and [kdos-notice](#port-kdos-notice) do that job here.

Without a service manager nothing restarts plasmashell after it exits, and it exits on purpose when
its compositor goes away: `shell/main.cpp` unsets `QT_WAYLAND_RECONNECT` for itself. Upstream's
user unit, which `build.sh` removes, carries the `Restart=on-failure` that would bring it back. The
module of [kded-kdos](#port-kded-kdos) starts it again instead (see
[How plasmashell is kept running](../../../../docs/kdos/04-programs/plasma-shell.md#how-plasmashell-is-kept-running)).

`startplasma-wayland` sets `XDG_MENU_PREFIX=plasma-`, so inside a session KService builds the
application tree from `/etc/xdg/menus/plasma-applications.menu`. A program whose environment lacks
the prefix, such as one run by `sudo` with a reset environment or from a timer, reads
`applications.menu` instead. No other package installs that file, so KService then builds an empty
tree and "Open With" lists nothing. `build.sh` links `applications.menu` to
`plasma-applications.menu`, as Chimera does.

The Users module hashes a new password itself and hands the hash to `accounts-daemon`. With
libxcrypt, which is not a port, it would ask `crypt_gensalt()` for the system's preferred method.
Without it the module makes a `$6$` (SHA-512) salt of 16 random characters, which musl's `crypt()`
implements. The module enrols fingers through [fprintd](#port-fprintd) on the system bus, and shows
its fingerprint controls only when fprintd reports a reader.

Three optional packages are looked for with `pkg-config`, and no switch can refuse them:

- `flatpak`, for notification grouping for Flatpak applications;
- `systemd`, for the autostart module's journal view of a unit and the systemd start-up targets;
- `libxcrypt`.

None is a port, so none is found. The configure step also reports two run-time packages. One is
`kio-fuse`, which it looks for in the build root only. The other is `appmenu-gtk-module`, the GTK
module through which `gmenu-dbusmenu-proxy` receives a GTK program's menu bar. It is not a port, so
a GTK program keeps its menu bar in its own window.

The configure step checks none of the following packages, so each is in `depends` for run time:

- [kde-cli-tools](#port-kde-cli-tools) and [kactivitymanagerd](#port-kactivitymanagerd) are
  programs the session runs.
- [milou](#port-milou) and [qt6-qt5compat](#port-qt6-qt5compat) provide QML modules that
  plasmashell and KRunner import.
- [kio-extras](#port-kio-extras) draws the wallpaper chooser's thumbnails.
- [kio-fuse](#port-kio-fuse) gives a program that is not a KDE one a local path for a remote file.
- [plasma-integration](#port-plasma-integration) and [breeze](#port-breeze) are the Qt platform
  theme and the widget style and colours that the Breeze look-and-feel package names.
- [tzdata](#port-tzdata) and [musl-locales](#port-musl-locales) are what the clock and Region &
  Language read.
