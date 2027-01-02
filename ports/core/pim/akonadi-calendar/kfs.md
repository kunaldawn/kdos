## About

This library keeps calendars in [akonadi](#port-akonadi). KOrganizer, Merkuro and
[calendarsupport](#port-calendarsupport) use it, and `kalendarac` shows the reminders.

## Notes

`kalendarac` starts at every login, from its autostart entry. It only waits until something else
starts the Akonadi server, so a session without a PIM program starts no Akonadi. Keep that true on a
bump.
