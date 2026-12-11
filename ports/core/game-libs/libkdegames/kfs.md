## About

libkdegames is the library under the KDE games: it holds the parts they have in common. It
provides:

- the themed card decks and the game theme selector;
- high-score tables;
- the difficulty setting;
- the standard game actions and menus;
- the QGraphicsView and QtQuick rendering helpers;
- network game discovery over DNS-SD, a way of finding services on the local network;
- the game sound engine, which plays effects through [openal-soft](#port-openal-soft) and decodes
  them with [libsndfile](#port-libsndfile).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
