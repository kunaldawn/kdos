## About

Telly Skout is a TV guide. It lists what is on for a chosen set of channels and shows each
programme's details. The listings come from the German TV Spielfilm site or from any XMLTV file
or URL; XMLTV is an XML file format for TV programme listings.

It is a Kirigami application; Kirigami is KDE's toolkit for building application interfaces. The
fetched listings are kept in an SQLite database through Qt SQL.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON` — Makes crash handling through
  [kcrash](#port-kcrash) a requirement. Upstream asks for it as an optional component and leaves
  crash handling out without it; required, a missing one stops the configure.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the text of the
  program in other languages. The package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

On Linux Kirigami is a QML module the window imports, not something the configure looks for. The
desktop style is a `TYPE RUNTIME` package, CMake's label for one that is needed only when the
program runs. [kirigami](#port-kirigami) and [qqc2-desktop-style](#port-qqc2-desktop-style) are
in `depends`, the recipe's list of required packages, so both are installed.

The built-in source covers German channels only; elsewhere an XMLTV source has to be configured.

The test and benchmark programs are compiled whatever `BUILD_TESTING` says and are not installed.
