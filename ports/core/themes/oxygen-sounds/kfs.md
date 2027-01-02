## About

This is KDE's earlier sound theme, kept as a choice beside [Ocean](#port-ocean-sound-theme) in
System Settings.

## Flags

- `-D KF5_SUPPORT=OFF` — Upstream also copies the sounds into `/usr/share/sounds` for KDE Frameworks
  5 programs, which KDOS does not have.

## Notes

Keep [qt6-qtbase](#port-qt6-qtbase) in `depends`, although the port is only data. The configure asks
Qt's `qtpaths` where to install and stops without it.
