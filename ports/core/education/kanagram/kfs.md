## About

Kanagram is KDE Education's anagram game. It scrambles a word from a vocabulary list and the
player puts the letters back in order, with a hint and a spoken pronunciation on request.

The lists are KVTML documents, KDE's file format for vocabulary, read through
[libkeduvocdocument](#port-libkeduvocdocument). The player can write new ones in the game's own
editor.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6TextToSpeech=ON` — Stops the configure step with an error if
  Qt Text to Speech from [qt6-qtspeech](#port-qt6-qtspeech) is missing. Upstream looks for it
  quietly and, without it, builds a game that cannot say the word.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The word lists are not in this package. Kanagram reads the shared ones that
[kdeedu-data](#port-kdeedu-data) installs under `/usr/share/apps/kvtml/<language>`. Without that
port the game starts with no vocabulary, so the port is in `depends` for run time.

The vocabulary settings page has a button for downloading more lists. The button is
[knewstuff](#port-knewstuff)'s, and it hides itself on KDOS, where KNewStuff, KDE's framework for
downloading extra content from inside a program, is switched off
(`[KDE Action Restrictions][$i] ghns=false` in `/usr/share/kdos/xdg/kdeglobals`). The lists
kdeedu-data installs are the ones the game offers.

The game screen is QML that imports `QtMultimedia` for its sounds. CMake does not check for it,
so [qt6-qtmultimedia](#port-qt6-qtmultimedia) is named in `depends`.

Upstream's `CMakeLists.txt` sets `CMAKE_CXX_FLAGS_RELEASE` to `-Wall -Wno-switch -O2`. That
replaces CMake's default for the Release build, `-O3 -DNDEBUG`. The tree's `CXXFLAGS` still come
first, so Kanagram builds at `-O2` with `assert()` compiled in. No flag changes this, because a
plain `set()` in the project overrides a cache value given with `-D`.

`KAboutData` gives the window the app_id `org.kde.kanagram`, the name of upstream's entry. The
app_id is the name a Wayland window announces, and the desktop uses it to match the window to its
menu entry.
