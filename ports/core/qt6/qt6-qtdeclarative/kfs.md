## About
Qt Declarative is QML and Qt Quick, in which Plasma and most KDE applications write their interface.

## Notes
[qt6-qtsvg](#port-qt6-qtsvg) is in `depends` for the `VectorImage` item, and [python3](#port-python3)
because a script generates part of the JavaScript engine.

Both patches are for the screen reader. Without them Orca does not read the control a Tab reaches in
System Settings' sidebar, or the name of a password field. `sidebar-list-focus.patch` in
[systemsettings](#port-systemsettings) relies on the first.
