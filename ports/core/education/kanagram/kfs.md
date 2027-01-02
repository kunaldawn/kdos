## About
KDE's anagram game, with a hint and a spoken word.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6TextToSpeech=ON` — Without it, a missing
  [qt6-qtspeech](#port-qt6-qtspeech) gives a game that cannot speak.

## Notes
- The word lists are [kdeedu-data](#port-kdeedu-data)'s. Without that port the game has no words.
- The game imports `QtMultimedia`, and CMake does not check for it; only `depends` brings it.
