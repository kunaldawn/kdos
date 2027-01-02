## About

Layer Shell Qt lets a Qt window be a panel, a desktop or an overlay instead of an ordinary window.
Plasma's panels, the lock screen and KRunner use it.

## Notes

It uses Qt's private Wayland API, which changes between releases. Rebuild it with every
[qt6-qtwayland](#port-qt6-qtwayland) bump.
