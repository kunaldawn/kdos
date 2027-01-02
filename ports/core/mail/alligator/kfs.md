## About
Alligator is KDE's small feed reader for RSS and Atom, which keeps entries for reading offline. Its
window fits a phone as well as a desktop.

## Notes
Keep [qqc2-desktop-style](#port-qqc2-desktop-style) and [kirigami-addons](#port-kirigami-addons) in
`depends`. configure does not check the first, or the second's QML modules. Without them the window falls
back to Qt's plain controls or does not load.
