## About

kde-gtk-config makes GTK programs follow Plasma's theme, fonts, icons, cursor and colours. A module of
[kded](#port-kded) writes them to GTK's `settings.ini`, to GSettings and to
[xsettingsd](#port-xsettingsd), which serves GTK programs under Xwayland.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_XSettingsd=ON` — stop when `xsettingsd` is missing; upstream only
  reports it, and the module runs it.

## Notes

Apply `first-login-config.patch` after `libadwaita-colors.patch`, whose code it changes.

`gsd-xsettings-with-portal.patch` works only with the patch in [gtk3](#port-gtk3) that opens the same
service beside the portal. Without both, a running GTK 3 program keeps its colours when the scheme
changes.

[dconf](#port-dconf) stays in `depends`, although nothing links it: without it GSettings are kept in
memory and no GTK 4 program sees them.

The module is the one writer of `~/.config/gtk-*`. What another tool writes there is lost at the next
change in Plasma.
