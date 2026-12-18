## About

eventviews is a library that holds the calendar views of KOrganizer, KDE's calendar program,
and of the PIM calendar plugins. A view is one way of laying a calendar out on screen. The
views are:

- the agenda: day, work week, week and the side-by-side multi-agenda;
- the month view;
- the timeline;
- the event and to-do lists;
- the journal view;
- "What's Next".

Each view reads its incidences from an [akonadi-calendar](#port-akonadi-calendar) model. An
incidence is one calendar entry: an event, a to-do or a journal. KOrganizer,
[incidenceeditor](#port-incidenceeditor) and the KOrganizer plugins in kdepim-addons link it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The timeline view is drawn with `KGantt6` from [kdiagram](#port-kdiagram). The views' holiday
marks come from [kholidays](#port-kholidays). The configure step requires both.

Upstream's `viewerapp` test program is built only with tests and installs nothing.
