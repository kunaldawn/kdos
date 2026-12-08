## About

KHolidays answers which days are public holidays in a region. It reads the answer from the holiday
plan files it carries for most countries and their subdivisions. It also computes seasons, sunrise
and sunset, moon phases and the astronomical events of a date. It has a QML module,
`org.kde.kholidays`, so a user interface written in QML (Qt's interface language) can use it.

The Plasma clock's calendar shows holidays through it, and [korganizer](#port-korganizer),
[merkuro](#port-merkuro) and [kalarm](#port-kalarm) use it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the program's messages in one other language, and
  `ecm_install_po_files_as_qm()` would compile each into a `.qm` file, the form Qt loads. The
  strings in the source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Patches

`system-flexlexer.patch` deletes the copy of `FlexLexer.h` the plan2 parser carries. The scanner
that [flex](#port-flex) generates is then compiled against the header that same flex installed.
The copy is older than flex 2.7, and `holidayscannerplan_p.h`, beside it, would include it ahead
of the system's. With the copy in place a 2.7 scanner stops at its own version check against it
("FlexLexer.h version mismatch"), and the members it calls (`yyread()`, `yy_hold_ptr`) are not
declared.

## Notes

The holiday plan files are written in a small language. The build generates the parser for that
language with two tools. [flex](#port-flex) writes the scanner, the code that splits the text into
words. [bison](#port-bison) (3.3.2 or newer) writes the code that checks those words against the
language's grammar. Both are requirements of the configure.

The QML module needs Qt Qml from [qt6-qtdeclarative](#port-qt6-qtdeclarative), which the configure
requires as well.
