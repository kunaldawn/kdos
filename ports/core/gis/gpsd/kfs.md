## Notes

The build drops `dbus_export`, `bluez`, `usb` and `ncurses` in silence when their library is
missing, so `depends` is what keeps them.

Build and install stay one `scons` run. A second `scons install` reads an option cache the first
does not leave, and fails.
