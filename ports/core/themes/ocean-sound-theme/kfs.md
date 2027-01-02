## About

Ocean is Plasma's sound theme: the short sounds for a login, a notification or a warning. An event
it has no sound for falls back to [sound-theme-freedesktop](#port-sound-theme-freedesktop).

## Notes

Keep [qt6-qtbase](#port-qt6-qtbase) in `depends`, although the port is only data. The configure asks
Qt's `qtpaths` where to install and stops without it.
