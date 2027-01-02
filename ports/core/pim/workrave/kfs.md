## About

Workrave reminds you to rest. It times short pauses, longer breaks with stretching exercises and a
daily limit on computer use, to help against repetitive strain injury.

## Flags

- `-D CMAKE_CXX_STANDARD_LIBRARIES=-lintl` — Links [libintl](#port-libintl) last, for GNU gettext's
  `_nl_msg_cat_cntr`, which musl does not have.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_fmt=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_spdlog=ON` — Without these
  Workrave tries to download a missing library.

## Notes

- **`workrave.gschema.override` turns off *Force the use of X11 on Wayland*.** On X11 Workrave sees
  input only in X11 windows, so its timers stand still while you work in others.
- **`WORKRAVE_BUILD_DATETIME` fixes the build date**, so two builds match.
- **`build.sh` deletes upstream's `/etc/xdg/autostart` entry**, which would start Workrave for every
  account. To start it at login, add it in System Settings under *Autostart*.
