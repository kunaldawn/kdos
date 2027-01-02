## About

Solaar pairs Logitech's wireless keyboards and mice, shows their battery and changes their settings.

## Notes

Keep `no-uinput-grant.patch`. With write access to `/dev/uinput`, any program of the user can type
into every window, a password prompt included. Without it, a Solaar rule that presses a key or
clicks works only where [kdeconnect](#port-kdeconnect) is installed, which makes the same grant for
itself.

Solaar loads [libayatana-appindicator](#port-libayatana-appindicator) at run time, for its tray
icon. A build without it does not fail.
