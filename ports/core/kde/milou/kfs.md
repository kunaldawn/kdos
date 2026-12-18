## About

Milou draws search results. When you type in Plasma's search, the matches are found by runners,
the search plugins of [krunner](#port-krunner). Milou is the list that shows what they found.

Its QML module, `org.kde.milou`, is a results list over [krunner](#port-krunner)'s results model.
(QML is Qt's language for describing a user interface.) The list groups the matches by the runner
that found each one, and puts the favourite runners first. Two places show their matches through
it: the KRunner window of the Plasma shell, and the search field of [kwin](#port-kwin)'s Overview.

The port also installs the Search applet (`org.kde.milou`), a search field with the same list that
can be put on a panel.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues. kpkg, the KDOS
  package manager, removes every non-English catalogue from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Notes

Milou searches nothing itself. What a query finds is whatever the installed KRunner plugins
return, so the list grows with each port that installs a runner.

Its QML imports four modules when it runs:

- `org.kde.plasma.components` and `org.kde.plasma.extras` from [libplasma](#port-libplasma)
- `org.kde.ksvg` from [ksvg](#port-ksvg)
- `org.kde.kirigami` from [kirigami](#port-kirigami)

The build looks for libplasma and ksvg and stops without them. [kirigami](#port-kirigami) is in
`depends`, the recipe's list of the ports this one needs, for its QML module alone, and the build
does not look for it.
