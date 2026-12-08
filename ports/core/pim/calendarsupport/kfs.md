## About

calendarsupport is a library: the code that KOrganizer, KDE's calendar program, shares with the
calendar views. It holds:

- calendar printing: the day, week, month, year, to-do, journal and incidence layouts and their
  settings dialogs. An incidence is one calendar entry: an event, a to-do or a journal;
- the calendar selection model;
- the free/busy model, which says when a person is free or busy;
- attachment handling;
- event archiving;
- the incidence viewer;
- the `KCalPrefs` settings the calendar programs share.

[eventviews](#port-eventviews), [incidenceeditor](#port-incidenceeditor), KOrganizer,
akonadi-calendar-tools and akonadiconsole link it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — takes KMime, KDE's library for mail messages, from
  its Frameworks package. The configure step asks for `KF6Mime` first and falls back to the
  PIM-era `KPim6Mime`. With the flag `KF6Mime` is required, so the fallback can never be taken.
  [kmime](#port-kmime) installs `KF6Mime`.
- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Holidays printed on a calendar come from [kholidays](#port-kholidays). The notes editor is
`KF6TextCustomEditor` from [ktextaddons](#port-ktextaddons). The configure step requires both.

Printing goes through Qt's print support, which reaches CUPS, the printing service, at run time.
