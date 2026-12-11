## About

KBounce is a KDE arcade game. Balls bounce around a field, and you build walls to fence off parts
of it. You win a level when most of the field is filled. It is built on
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, the files
  that show the menus and messages in other languages; the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The desktop entry, the file that puts the game in the application menu, is KDOS's own, written
over upstream's. Its `StartupWMClass` is `org.kde.kbounce`. That is both the desktop file name
KAboutData sets and the window's Wayland app_id, the name a window reports to the desktop, so the
task manager can match the window to its entry.
