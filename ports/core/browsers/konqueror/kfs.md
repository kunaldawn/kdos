## About

Konqueror is KDE's browser and file manager in one window, on
[qt6-qtwebengine](#port-qt6-qtwebengine) and [kio](#port-kio).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Hunspell=ON` — With `WebEngineDictConverter`, converts
  [hunspell-en](#port-hunspell-en)'s dictionaries; without both, web forms have no spell checking.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QtTextToSpeech=ON` — Upstream's plugin names a target Qt 6 does not
  have and cannot build.

## Notes

`build.sh` deletes `webenginepart.upd`: it declares `Version=5`, which KF6's `kconf_update` refuses
with an error at every login.
