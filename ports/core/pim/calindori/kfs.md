## About

Calindori is the Plasma Mobile calendar. It keeps events and to-dos in local iCalendar files, not in
Akonadi. `calindac` shows its reminders.

## Notes

- `build.sh` deletes `calindac`'s autostart entry, which would run it in every session. Calindori
  starts it over D-Bus instead, so reminders come only once Calindori has been opened.
- [qqc2-desktop-style](#port-qqc2-desktop-style) is needed only at run time: `main.cpp` selects its
  style.
