## About

Calindori is the Plasma Mobile calendar. It keeps events and to-dos with reminders in local
iCalendar files, the standard file format for calendar data. It reads and writes them through
[kcalendarcore](#port-kcalendarcore) rather than through Akonadi, the storage service that
KOrganizer and Merkuro use.

Its companion `calindac` is the reminder daemon, a background program. It fires the
notifications for every calendar Calindori manages.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

`calindac` installs an XDG autostart entry, `/etc/xdg/autostart/org.kde.calindac.desktop`, and
`build.sh` deletes it. The entry's condition key defaults to true, so it would start the daemon
in every session of every user. [akonadi-calendar](#port-akonadi-calendar)'s `kalendarac`
already fires the desktop's calendar reminders.

The D-Bus service file, `org.kde.calindac.service`, stays. Through it Calindori starts
`calindac` when it opens, so its reminders fire in a session where Calindori has run. If you
want them at every login, copy the entry from the source's `calindac/` directory into
`~/.config/autostart`.

To wake a suspended machine for a reminder, `calindac` asks `org.kde.Solid.PowerManagement` on
the session bus, which PowerDevil serves. PowerDevil is installed with the Plasma session, so
this application port does not name it in `depends`. Without it, reminders still fire while the
machine is awake but cannot wake it.

- Attendees are picked from [kpeople](#port-kpeople).
- The entry claims `text/calendar`. Which program opens a calendar file is set in
  `mimeapps.list`, where KDOS names Thunderbird.
- [qqc2-desktop-style](#port-qqc2-desktop-style) is in `depends` because `main.cpp` selects its
  `org.kde.desktop` style when no other is set.
- `KAboutData` gives the window the app_id `org.kde.calindori`, the name of upstream's entry.
