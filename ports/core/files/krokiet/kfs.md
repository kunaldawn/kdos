## About
Krokiet finds files you may not need: duplicates, similar pictures, videos and music, empty folders and
broken files. It deletes, moves or links only what you tick. It is the window of the Czkawka project.

## Flags
- `--package krokiet` — The source also holds a command-line tool and an older GTK window.
- `--features heif` — Compare HEIC pictures, through [libheif](#port-libheif).

## Notes
Keep `runtime` by hand. Slint, its toolkit, opens the Wayland, keyboard, EGL and font libraries by name
as it starts, and the video search runs `ffmpeg`. The program's own links show none of them.
