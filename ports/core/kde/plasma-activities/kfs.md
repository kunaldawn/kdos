## About

Plasma Activities is the client side of activities. An activity is a separate set of windows,
files and widgets that a person switches between. The activity manager, kactivitymanagerd, is a
daemon (a program that runs in the background), and this library is how other programs talk to it.

The library and its QML module, `org.kde.activities`, do two things over D-Bus, the message bus
that desktop programs talk over:

- They ask the activity manager which activities exist and which one is current.
- They tell it which files and applications are in use, so that it can keep its record.

The package also installs `plasma-activities-cli6`, a command that lists, creates, switches and
removes activities from a shell.

The Plasma shell and KWin link the library, and so do Gwenview, kio-extras and the PIM modules
that tag what they open.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Tells the build not to process translations. Every KDE port
  passes it, so a later release that adds translations stays English-only with no change to the
  recipe (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  This release carries none, and CMake reports the variable as unused.
- `-D PLASMA_ACTIVITIES_LIBRARY_ONLY=OFF` — Builds the QML module beside the library. Off is
  upstream's default, and Plasma's activity switcher is written in QML that imports the module.

## Notes

The library does nothing without [kactivitymanagerd](#port-kactivitymanagerd), the daemon that
owns the name `org.kde.ActivityManager` on the session bus, the D-Bus of one logged-in user.

The recipe cannot name the daemon in `depends`, its list of the ports it needs. The daemon is a
session port, in the phase `50_desktop`, and this library is built earlier, in `43_toolkits`, for
the applications that link it. The `kde-plasma` meta port installs the daemon.

Without the daemon every activity call returns an empty answer, and an application that links the
library runs as though activities were off.
