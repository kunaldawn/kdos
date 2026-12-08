## About

Kalk is KDE's convergent calculator. "Convergent" means one interface that fits a phone as well as
a window; Kalk is a Kirigami application, written with KDE's toolkit for such interfaces. It
offers an expression line with a history, a function pad, a binary and hexadecimal pad and a unit
converter.

Expressions are evaluated by [libqalculate](#port-libqalculate), and units come from
[kunitconversion](#port-kunitconversion). [kcalc](#port-kcalc) is the calculator the desktop opens
by default; Kalk is installed beside it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS passes it
  because the package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`desktop-name.patch` changes the desktop entry, the file that puts the program in the application
launcher. It names the entry `Kalk`, with `Calculator` as its generic name, where upstream calls
it `Calculator`. The image carries several calculators, [kcalc](#port-kcalc),
[numbat](#port-numbat) and [Qalculate](#port-qalculate-qt) among them. Each visible entry has a
name of its own so the launcher can tell them apart; a bare `Calculator` says nothing about which
program it starts.
`testing/preflight.sh` refuses two visible entries that share a name.

## Notes

`pkg_search_module(QALCULATE libqalculate>4.7.0 REQUIRED IMPORTED_TARGET)` makes libqalculate a
requirement of the configure: the configure looks for the library through
[pkgconf](#port-pkgconf) and stops if it is missing.

The QML interface imports [kirigami-addons](#port-kirigami-addons) and is drawn through
[qqc2-desktop-style](#port-qqc2-desktop-style). Both are in `depends` because the program needs
them at run time.
