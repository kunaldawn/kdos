## About

KReversi is KDE's Reversi board game. You play against the computer or a second player. It is
built on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, the files
  that hold the program's text in other languages. The image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The desktop entry, the file that lists the game in the application menu, is KDOS's own. The build
writes it over upstream's. Its `StartupWMClass` is `org.kde.kreversi`. That is the desktop file
name KAboutData sets (KAboutData is the KDE class in which a program describes itself) and also
the window's Wayland app_id, so the task manager can match the window to its entry.
