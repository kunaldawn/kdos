## About

KWidgetsAddons is the KDE Frameworks collection of extra Qt Widgets. A widget is a ready-made
piece of a window, such as a button or a list. This library adds the ones KDE dialogs are built
from: message boxes and the `KMessageWidget` banner, collapsible group boxes, page dialogs, the
font and date choosers, ratings, the action menus and toolbar helpers.

It has no dependency beyond Qt Widgets, and many KDE libraries and applications with a window link
it.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no Qt Designer plugin for the widgets, which upstream
  builds by default. Qt Designer is Qt's program for laying out windows by drawing them.
- `-D BUILD_PYTHON_BINDINGS=OFF` — Build no Python bindings, the glue that lets a Python program
  call the library. Upstream's default is on, and the configure step then requires Shiboken6 and
  PySide6, which this port's `depends` does not name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the library's messages translated into one language, and
  `ecm_install_po_files_as_qm()` would compile each one into a `.qm` file. KDOS passes the switch
  because the strings in the source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The switch also skips upstream's `en`
  catalogue, which holds only English plural forms, so a count in one of the widgets reads as the
  source spells it, with the `(s)` left in.

## Patches

`rest-day-contrast.patch` changes the colour that rest days are drawn in on the calendar.
`KDateTable` is the month grid of `KDatePicker` and of the Date & Time settings page. It marks
rest days in two places: the weekday headers of the days outside the locale's working week, and
every Sunday's date.

Upstream draws both in the fixed `Qt::darkRed`. That colour reads on a light ground, but on a dark
one it measures about 1.8:1, so under every dark KDOS accent (all but Paper) the Sunday column is
close to invisible. The figures here are WCAG contrast ratios, the accessibility standard's
measure of how far a colour stands out from the ground behind it; a higher ratio is easier to
read.

With the patch the table takes dark red or a light red (HSL 0°, 100%, 75%), whichever has the
higher WCAG contrast with the ground that cell is drawn on. The ground is the window colour for a
header and the cell's background for a date. Every dark KDOS accent then gives at least 6:1 with
the light red. Paper, like any light scheme, keeps upstream's dark red at about 10:1.

The selected day is drawn in the highlighted text colour even on a Sunday. No red reaches 3:1 on
the selection colour of any KDOS scheme (2.2 to 2.6:1), where the highlighted text gives 4.5:1 or
better.

A disabled table, such as the Date & Time page's calendar while the time is set automatically,
mixes the red toward the cell's ground until it contrasts no more than that cell's plain text,
which the palette's Disabled group dims. At full strength the rest days would be the only dates
that look clickable.

A high-contrast colour scheme still draws no red at all, as upstream does.

The patch is to be offered upstream as a merge request against `frameworks/kwidgetsaddons`.
