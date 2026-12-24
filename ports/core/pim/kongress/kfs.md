## About

Kongress is a companion application for conferences. It loads a conference's schedule as an
iCalendar feed through [kcalendarcore](#port-kcalendarcore), lists the talks by day and track,
and keeps your favourites. It reminds you of a talk before it starts, and shows the venue's floor
plan through [kosmindoormap](#port-kosmindoormap).

It is a Kirigami application: the window is written in QML, Qt's interface language, on
[kirigami](#port-kirigami) and [kirigami-addons](#port-kirigami-addons).

## Flags

- `-D REMINDERS_ENABLED=ON` — Build `kongressac`, the alarm client that raises a notification
  for a favourite talk. It is started over D-Bus, the message bus desktop programs use to call
  each other, by its service file, not from the menu. The option is on by default upstream. The
  recipe names it so the reminders cannot drop out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The map page imports `QtLocation` and `QtPositioning`, and the configure does not look for
either. [qt6-qtlocation](#port-qt6-qtlocation) and [qt6-qtpositioning](#port-qt6-qtpositioning)
are in `depends` so the page loads.

`kongressac` asks `org.kde.Solid.PowerManagement` to wake the machine for a reminder. That
service is PowerDevil's, part of the Plasma session. Without it a reminder still fires while the
machine is awake.

Conference schedules are fetched from the network when the person adds one.
