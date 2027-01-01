## About

Solaar manages Logitech's wireless keyboards and mice. It pairs a device with a Unifying, Bolt or
Lightspeed receiver, shows its battery, and changes the settings the device itself keeps. It talks
to the receiver through its `/dev/hidraw` node.

## Notes

`no-uinput-grant.patch` removes one line of upstream's udev rule, the one that gives the user at
the desk write access to `/dev/uinput`. That device creates a keyboard, so any program of that
user could then type into every window, a password prompt included. Solaar uses it for one
thing: a rule whose action presses a key, clicks or scrolls. [kdeconnect](#port-kdeconnect), which
is in the base, makes the same grant for its own use, so those actions work where it is installed
and do nothing where it is not. The rest of the rule stays, so the receivers need no password.

`build.sh` writes the desktop entry. Upstream's names no `StartupWMClass`, and its translations
are of languages the image does not carry.

The tray icon goes through [libayatana-appindicator](#port-libayatana-appindicator), which is the
StatusNotifierItem protocol Plasma's tray speaks. Solaar imports it by name at run time, so a build
without it does not fail.
