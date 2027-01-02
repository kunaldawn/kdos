## About

Plasma Desktop is the part of Plasma that you see and click: the desktop, the panel, Kickoff, the task
manager, the lock screen's picture, and the System Settings modules for input, accessibility and the
session. `plasmashell`, the program that loads them, comes from
[plasma-workspace](#port-plasma-workspace).

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_AccountsQt6=ON` — With the same switch for `KAccounts6`, leaves out the
  KDE Store sign-in, whose libraries are ports but not in `depends`.

## Notes

- **Two patches need a partner in [plasma-workspace](#port-plasma-workspace)**: `sandbox-badge.patch`
  its patch of the same name, and `lockscreen-osk-button.patch` its `osk-draws-keyboard.patch`. Without
  them the tooltip has no box line, and the lock screen's keyboard button does not follow the input
  method.
- **`lockscreen-clock.patch` keeps the clock in the top 19% of the screen**, above the mark of
  [kdos-wallpapers](#port-kdos-wallpapers). Change both together.
- **The KDOS desk's width limits count on `kickoff-label-size.patch`.** Without it, Start's label
  is drawn at more than twice the size.
- **Ship no `kxkbrc` with a layout list.** KWin reads `LayoutList` even when layouts are turned off, so
  the file would hide the system's own layout.
- **The configure does not stop without [noto-emoji](#port-noto-emoji),
  [kactivitymanagerd](#port-kactivitymanagerd) or [kpipewire](#port-kpipewire)**, which the emoji
  selector, the activities and the window thumbnails need at run time.
