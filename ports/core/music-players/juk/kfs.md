## About

JuK is KDE's jukebox, a program for organising and playing a music collection. It offers:

- a collection list of every track it has been pointed at;
- playlists, and search playlists that fill themselves from a query;
- a tag editor, for the title, artist and similar details stored inside a music file;
- a file renamer that builds names from tags;
- cover art.

It plays through Qt Multimedia, so through [qt6-qtmultimedia](#port-qt6-qtmultimedia)'s FFmpeg
backend, and reads and writes tags with [taglib](#port-taglib).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Every framework JuK uses, KDocTools for its handbook among them, is a required component of one
`find_package(KF6 … REQUIRED)` call, and Taglib is `REQUIRED` beside it. A missing library
therefore stops the configure step, and there is nothing optional for the recipe to pin.

Three things JuK asks for at run time come from the Plasma session rather than from `depends`:

- Its global play, pause and skip shortcuts are registered with kglobalacceld.
- The tray icon needs a StatusNotifierItem host.
- While it plays, it holds a sleep inhibition through PowerDevil's
  `org.kde.Solid.PowerManagement`.

Outside that session each one is skipped without an error.

The Last.fm scrobbler keeps its credentials in [kwallet](#port-kwallet). When no wallet can be
opened it stores them in plain text in JuK's own configuration file, `jukrc`, and says so.
