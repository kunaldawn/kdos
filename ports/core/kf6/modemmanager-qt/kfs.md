## About

ModemManagerQt lets a Qt program work with mobile broadband modems. ModemManager is the daemon (a
background program) that controls them, and it is reached through a D-Bus API, D-Bus being the
message bus programs on one machine use to talk to each other. ModemManagerQt is the Qt wrapper
around that API. It presents modems, their SIM cards, signal quality, location, SMS messages and
voice calls as Qt objects.

Plasma's network applet shows mobile broadband through it, and [kdeconnect](#port-kdeconnect)
links it.

## Flags

- `-D BUILD_EXAMPLES=OFF` — Build none of the example programs. This is upstream's default,
  written out so that the recipe states it.

## Notes

The configure step, where CMake checks what the build needs, requires ModemManager 1.0 or newer.
CMake finds it through pkg-config, the tool that tells a build where an installed library is. The
build needs it for the headers that give ModemManager's D-Bus interface names and enumerations.
[modemmanager](#port-modemmanager) and [pkgconf](#port-pkgconf) are in `depends` for them.

At run time the library talks to the daemon over the system bus.

The source carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`.
