## About

KHolidays answers which days are public holidays in a region, from the holiday plan files it
carries for most countries and their subdivisions, and computes seasons, sunrise and sunset, moon
phases and the astronomical events of a date. It has a QML module, `org.kde.kholidays`. The Plasma
clock's calendar shows holidays through it, and [korganizer](#port-korganizer),
[merkuro](#port-merkuro) and [kalarm](#port-kalarm) use it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`,
  which `ecm_install_po_files_as_qm()` would compile into `.qm` files. The strings in the source
  are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Patches

`system-flexlexer.patch` deletes the copy of `FlexLexer.h` the plan2 parser carries, so the
scanner [flex](#port-flex) generates is compiled against the header that same flex installed.
The copy predates flex 2.7, and `holidayscannerplan_p.h`, beside it, would include it ahead of
the system's: a 2.7 scanner then stops at its own version check against the copy ("FlexLexer.h
version mismatch"), and the members it calls (`yyread()`, `yy_hold_ptr`) are not declared.

## Notes

The holiday plan files are written in a small language whose parser the build generates with
[flex](#port-flex) and [bison](#port-bison) (3.3.2 or newer); both are requirements of the
configure. The QML module needs Qt Qml from [qt6-qtdeclarative](#port-qt6-qtdeclarative), which
the configure requires as well.
