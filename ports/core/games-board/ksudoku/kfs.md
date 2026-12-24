## About

KSudoku is a Sudoku game that generates puzzles and solves them. Its puzzles run from 4×4 grids
through jigsaw and killer variants to the 3-D Roxdoku cubes. It is built on
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, the files
  that hold the program's text in other languages. The image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenGL=ON` — Makes the configure step require OpenGL, the 3-D
  drawing interface that [libglvnd](#port-libglvnd) and [mesa](#port-mesa) provide. The 3-D Roxdoku
  puzzles need it. Upstream leaves Roxdoku out without OpenGL and GLU, and [glu](#port-glu) is in
  `depends` for the second.

## Notes

The desktop entry, the file that lists the game in the application menu, is KDOS's own. The build
writes it over upstream's. Its `StartupWMClass` is `org.kde.ksudoku`. That is the desktop file
name KAboutData sets (KAboutData is the KDE class in which a program describes itself) and also
the window's Wayland app_id, so the task manager can match the window to its entry.
