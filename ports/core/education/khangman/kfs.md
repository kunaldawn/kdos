## About
KDE's hangman game, for learning vocabulary.

## Notes
- The word lists are [kdeedu-data](#port-kdeedu-data)'s. Without that port the game has no words.
- The interface imports QML modules of [kirigami](#port-kirigami),
  [kirigami-addons](#port-kirigami-addons), [knewstuff](#port-knewstuff) and
  [qt6-qtmultimedia](#port-qt6-qtmultimedia). CMake checks for none of them; only `depends` brings
  them.
