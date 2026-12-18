## About

kde-gtk-config makes GTK applications follow Plasma's settings. GTK is the toolkit that many
applications outside KDE draw their windows with, and it keeps its own settings, separate from
Plasma's.

The work is done by a kded module called `gtkconfig`. kded is the KDE daemon that hosts small
background modules for the session. The module watches the Plasma configuration and writes the
theme, icon theme, cursor, fonts, colour scheme and window-button layout to every place a GTK
program reads them:

- `settings.ini`, for GTK 3 and 4.
- GSettings, the settings store that GTK programs read through GIO.
- The XSETTINGS that [xsettingsd](#port-xsettingsd) serves to GTK programs under Xwayland.
  XSETTINGS is the way a program written for the X11 display system receives desktop settings.

The module also renders CSS for client-side window decorations, the title bars that a GTK
program draws for itself. The CSS gives [breeze-gtk](#port-breeze-gtk)'s decorations Plasma's
button set and colours.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips compiling interface translations. The project ships
  none, so this changes nothing today. Every KDE recipe passes it, so a catalogue added upstream
  is skipped as well (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_XSettingsd=ON` — Makes `xsettingsd` a requirement of the
  configure. Upstream looks for the program only to report it. The module needs it at run time:
  it starts `xsettingsd`, or sends it `SIGHUP`, whenever a setting changes. Without it a GTK
  program under Xwayland keeps the settings it started with.

## Patches

Each patch is to be offered upstream; the merge requests are to be opened against
`plasma/kde-gtk-config`, and each entry names its own once it exists.

`libadwaita-colors.patch` — This patch makes libadwaita programs use the KDE colour scheme.
libadwaita is the GNOME library that many GTK 4 applications are built on. It draws only from
its own named colours and, from 1.6, from CSS variables, never from the GTK theme. The Breeze
colour names alone therefore leave a libadwaita program in Adwaita's palette under every KDE
scheme. The patch writes the accent, status, window, view, header bar, sidebar, card, dialog,
popover and thumbnail colours from the same KColorScheme sets into the `colors.css` the kded
module already maintains. It writes them as `@define-color` names for GTK 3 and 4, and for GTK 4
also as the `:root` custom properties libadwaita 1.10 reads. GTK 3 cannot parse custom
properties, so only `gtk-4.0/colors.css` carries them. KDOS writes nothing under
`~/.config/gtk-*`: this module is the one writer.

`gsd-xsettings-with-portal.patch` — This patch keeps the module's `org.gtk.Settings` service
running on KDOS. The module serves `org.gtk.Settings` on every Wayland session, but upstream
skips it when `GTK_USE_PORTAL` is `1`. Every KDOS login exports that variable
(`/etc/profile.d/10-wayland.sh`) and kded inherits it. The variable is about the GTK programs'
dialogs, not about kded. The service matters because GTK 3 on Wayland reads `gtk-modules` only
from that service's `Modules` property and ignores the line in `settings.ini`. Without the
service `colorreload-gtk-module` never loads, and a running GTK 3 program keeps its colours
through every colour-scheme change. The same variable sends GTK 3 to the Settings portal for its
other settings, and an unpatched GTK 3 then never opens this service. [gtk3](#port-gtk3) carries
the patch that opens it beside the portal, and the two patches are needed together.

`first-login-config.patch` — This patch handles two problems at a new user's first login. The
first is a missing directory. `~/.config/gtk-4.0` does not exist when the module
writes `gtk.css` and `colors.css`, and Qt's file open does not make a missing directory, so a
GTK 4 or libadwaita program wears stock Adwaita until the next colour change. The patch creates
each GTK config directory before writing into it. The second is a matter of timing. At the same
login `kconf_update`'s `gtk_theme` step writes `gtk-theme-name=Breeze` into
`gtk-3.0/settings.ini` while kded is already running and after the module has read that file.
Unpatched, the module takes the theme for unset and removes Breeze's `window_decorations.css`
and button assets. The patch takes the name from GSettings, which holds the same value, whenever
`settings.ini` names none. It is applied after `libadwaita-colors.patch`, whose
`modifyColorsCssFile` it touches.

## Notes

[sassc](#port-sassc), a compiler that turns SCSS style sheets into CSS, runs at build time.
`kded/scss/build_decorations_css.sh` uses it to compile `window_decorations.scss` into the CSS
installed as `/usr/share/themes/Breeze/window_decorations.css`, beside
[breeze-gtk](#port-breeze-gtk)'s theme. The configure stops without it.

The module also relies on these ports at run time:

- [dconf](#port-dconf) is GIO's persistent backend, and GSettings keeps what the module writes
  only through it. Without dconf the values are held in memory by the writing process and no
  GTK 4 program sees them.
- [breeze-gtk](#port-breeze-gtk) is the theme the module selects by default. It and dconf are in
  `depends` for run time.
- [gsettings-desktop-schemas](#port-gsettings-desktop-schemas) is checked at build time and read
  at run time. A key whose schema is missing is skipped.

kded loads the module when the session starts, and the module is the one writer of GTK settings.
A GTK setting changed by another tool is overwritten at the next Plasma change.
