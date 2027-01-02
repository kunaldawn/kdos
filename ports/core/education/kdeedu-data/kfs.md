## About
The vocabulary lists and icons that KDE's education programs share. [kanagram](#port-kanagram) and
[khangman](#port-khangman) take their words from it, and [kmplot](#port-kmplot) its toolbar icons.

## Notes
- Nothing is compiled, but configure needs Qt's `qtpaths`. That is why
  [qt6-qtbase](#port-qt6-qtbase) is in `depends`.
- The files must stay in `/usr/share/apps/kvtml`, where
  [libkeduvocdocument](#port-libkeduvocdocument) looks.
- The lists in other languages are lessons, not translations. Do not prune them.
