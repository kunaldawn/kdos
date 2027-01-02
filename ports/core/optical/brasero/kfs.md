## About
[Brasero]{.idx} is GNOME's disc burner for data, audio and video discs. Each way of writing is a
plugin that links a library or runs a program.

## Flags
- `-Dcdrtools=false`, `-Dcdrkit=false` — build no plugins for two suites that are not ports.
- `-Dsearch=disabled` — no search pane, which needs Tracker.

## Notes
Every `Exec` line of the desktop entry sets `GDK_BACKEND=x11`, because the dialogs and the video
preview take X11 window ids. Keep it when you change the entry.
