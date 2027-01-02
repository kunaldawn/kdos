## About

Kongress shows a conference's schedule, reminds you of the talks you marked and shows the floor
plan. `kongressac` shows the reminders.

## Flags

- `-D REMINDERS_ENABLED=ON` — the default, pinned so that the reminders cannot drop out.

## Notes

[qt6-qtlocation](#port-qt6-qtlocation) and [qt6-qtpositioning](#port-qt6-qtpositioning) are needed
only at run time, by the map page, and configure does not look for them. Keep them in `depends`.
