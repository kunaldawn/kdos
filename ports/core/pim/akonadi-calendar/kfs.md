## About

akonadi-calendar is the library that keeps calendars in [akonadi](#port-akonadi), the service
that stores mail, contacts and calendars for the KDE PIM (personal information management)
applications. A program that shows or edits an Akonadi calendar uses it. It holds:

- the calendar models (`ETMCalendar`), which hand a calendar's entries to a program;
- the incidence changer that every calendar edit goes through. An incidence is one calendar
  entry: an event, a to-do or a journal;
- iTIP handling: the invitations, replies and cancellations that travel by mail, sent through
  [kmailtransport](#port-kmailtransport) and composed with [messagelib](#port-messagelib);
- the serializer plugins that store events, to-dos and journals as Akonadi items;
- a KCalendarCore plugin that offers Akonadi calendars to any program using KCalendarCore;
- `kalendarac`, the reminder daemon (a background program) that shows alarm notifications.

KOrganizer, Merkuro, [calendarsupport](#port-calendarsupport) and the Digital Clock's PIM events
link or load it.

## Flags

- `-D BUILD_PYTHON_BINDINGS=OFF` — builds no Python bindings, the code that lets a Python program
  call the library. Upstream's default is on, and the configure step then requires Shiboken6 and
  PySide6, which are not ports.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — takes KMime, KDE's library for mail messages, from
  its Frameworks package. The configure step asks for `KF6Mime` first and falls back to the
  PIM-era `KPim6Mime`. With the flag `KF6Mime` is required, so the fallback can never be taken.
  [kmime](#port-kmime) installs `KF6Mime`.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Signed and encrypted invitations go through GpgME, the library that programs use to reach
GnuPG. The configure step requires [gpgmepp](#port-gpgmepp), [qgpgme](#port-qgpgme) and
[libkleo](#port-libkleo) for it.

`kalendarac` installs an XDG autostart entry, `org.kde.kalendarac.desktop`. Plasma starts every
such entry at login, and starts this one unless `kalendaracrc` sets `[General] Autostart=false`.

The daemon does not start the Akonadi server on its own. Akonadi is set up the first time a PIM
program runs. Until then `kalendarac` only waits for somebody else to start the server, so a
session in which no PIM program has run starts no Akonadi. On KDOS the default mail and calendar
program is Thunderbird, which uses no Akonadi, so by default no session starts one.

The port also installs a D-Bus service file for `kalendarac`. It lets the Digital Clock and the
PIM programs start the daemon on demand as well.
