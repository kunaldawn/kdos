## About

KNotifications is the library a KDE program uses to send a desktop notification. The notification
travels over D-Bus, the message bus that programs on one machine use to talk to each other,
through the freedesktop `org.freedesktop.Notifications` interface. In a Plasma session
`plasmashell` from [plasma-workspace](#port-plasma-workspace) owns the interface's name.

The library also plays a notification's event sound, through [libcanberra](#port-libcanberra),
which the configure step requires on Linux. A program describes its events in a `.notifyrc` file.
The QML module `org.kde.notification` offers the same API to Qt Quick programs.

## Flags

- `-D BUILD_PYTHON_BINDINGS=OFF` — Build no Python bindings, the layer that lets a Python program
  call the library. Upstream's default is on, and the configure step then requires Shiboken6 and
  PySide6, which this port's `depends` does not name.

## Notes

The QML module is built only when the configure step finds Qt Qml. Upstream looks for it quietly
and as optional (`find_package(Qt6 ${REQUIRED_QT_VERSION} QUIET OPTIONAL_COMPONENTS Qml)`), so a
missing [qt6-qtdeclarative](#port-qt6-qtdeclarative) leaves the module out with no message.

`build.sh` therefore checks after the install that `org/kde/notification/qmldir`, the file that
describes the module, is in the package. If it is not, the build fails. Without the check, a Qt
Quick program that imports the module would fail only when it starts.
