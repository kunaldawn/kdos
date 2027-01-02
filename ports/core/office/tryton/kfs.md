## About
The GTK client of the Tryton business platform, on which GNU Health runs. The data is on a Tryton
server elsewhere.

## Notes
- Keep `series = 7.0`, the series of GNU Health. A client speaks only to a server of its own series.
- The bundle holds GooCalendar, the widget of the calendar view. [python3-hatch-tryton](#port-python3-hatch-tryton)
  is needed to build it.
- After the login, the window's app_id contains a hash of the server's address. No `StartupWMClass` can
  match that window.
