## About

xdg-desktop-portal-gtk is the GTK backend behind [xdg-desktop-portal](#port-xdg-desktop-portal),
the service through which an application asks the desktop for something. A backend is the program
that answers such a request. On KDOS this one serves three interfaces the Plasma backend leaves to
it:

- Settings, for the GNOME and GTK keys;
- Print and Email, for a caller that asks this backend by name.

Every other interface is [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde)'s.

## Flags

- `-Dsettings=enabled` — Serve the Settings portal, which hands an application the desktop's
  settings. This backend serves every `org.gnome.desktop.*` key from GSettings, GNOME's settings
  store, and `org.gnome.fontconfig`. Among those keys are the GTK theme, the icon and cursor
  themes, the fonts, `gtk-im-module` and the window-button layout in
  `org.gnome.desktop.wm.preferences`.

  GTK 4 on Wayland reads every one of those settings from the portal whenever it answers, and none
  from `settings.ini`. A key no backend returns takes GTK's built-in fallback. GTK 3 on Wayland
  does the same wherever `GTK_USE_PORTAL` is `1`, which is every host login and every box, with
  two exceptions:

  - `gtk-modules` and `gtk-fontconfig-timestamp` come from kde-gtk-config's `org.gtk.Settings`.
    The host's [gtk3](#port-gtk3) is patched to open that service beside the portal. A box's own
    GTK 3 is not, and its filtered bus does not reach the service.
  - `gtk-im-module` is set to `wayland` by GTK 3 itself on a compositor offering `text-input-v3`,
    above whatever the portal returns.

  The Plasma backend serves only `org.kde.*` and `org.freedesktop.appearance`. Without this
  backend a GTK 4 program takes `gtk-im-module` `simple` and gets no input method, draws
  `menu:close` as its header-bar buttons, and wears Adwaita's icons, cursor and font.

  The value is `enabled` rather than `auto` so that a missing
  [gsettings-desktop-schemas](#port-gsettings-desktop-schemas) or [fontconfig](#port-fontconfig)
  fails the configure, instead of building the backend without the interface.
- `-Dwallpaper=disabled`, `-Dappchooser=disabled`, `-Dlockdown=disabled` — Leave out three
  interfaces. The Plasma backend serves wallpaper and the application chooser, and lockdown has no
  settings source on KDOS.

## Notes

The values this backend serves are GSettings. [kde-gtk-config](#port-kde-gtk-config)'s kded module
writes them from the Plasma settings, through [dconf](#port-dconf). When a key changes, the backend
announces it with `SettingChanged`.

`kde-portals.conf`, which [plasma-workspace](#port-plasma-workspace) installs, names `kde;gtk;` for
Settings. Where both backends answer a key, as for `org.freedesktop.appearance`, the front end
takes the Plasma backend's, so the colour scheme and accent stay Plasma's. The portal file's
`UseIn=gnome` line is not consulted when a `-portals.conf` names the backend.

The install puts a systemd user unit under `/usr/lib/systemd`, which `build.sh` removes, since
KDOS has no systemd. The backend is started by D-Bus activation instead: the bus starts it from
its `.service` file's `Exec=` line.
