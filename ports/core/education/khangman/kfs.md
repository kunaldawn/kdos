## About

KHangMan is the hangman game from KDE Education, made for learning vocabulary. It picks a word
from a vocabulary list, the player guesses its letters, and a hint shows the meaning on request.
The lists are KVTML documents, KDE's file format for vocabulary, and the game reads them through
[libkeduvocdocument](#port-libkeduvocdocument). For 28 languages the game shows the special
characters of the alphabet as buttons.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure if
  [kdoctools](#port-kdoctools) is missing. Upstream marks it optional and, without it, skips the
  `doc/` directory and the handbook (the game's manual) with it.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS is English
  only, and the rule applied to every package would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The word lists belong to [kdeedu-data](#port-kdeedu-data), and the game reads them from
`/usr/share/apps/kvtml/<language>`. Upstream's `README_packagers` requires shipping at least its
English set, so that port is in `depends`.

The per-language files this package installs under `/usr/share/khangman` each hold an alphabet's
special characters. That is data, not a translation, so the language rule keeps it.

The game has an action that downloads more lists, and it shows that action only when KNewStuff is
allowed. KNewStuff is the KDE framework an application uses to download extra content. KDOS
switches it off (`[KDE Action Restrictions][$i] ghns=false` in `/usr/share/kdos/xdg/kdeglobals`),
so the kdeedu-data lists are the ones the game offers.

The interface is written in QML, Qt's language for describing user interfaces. It imports
`org.kde.kirigami`, the kirigami-addons components, delegates and formcard modules,
`org.kde.newstuff` and `QtMultimedia`. CMake checks for none of them, so
[kirigami](#port-kirigami), [kirigami-addons](#port-kirigami-addons),
[knewstuff](#port-knewstuff) and [qt6-qtmultimedia](#port-qt6-qtmultimedia) are named in
`depends`. The two fonts go to `/usr/share/khangman/fonts`, where only the game loads them.

`KAboutData` gives the window the app_id `org.kde.khangman`, the name by which a Wayland window
identifies its program. It is also the name of upstream's entry, the `.desktop` file that puts
the game in the menu.
