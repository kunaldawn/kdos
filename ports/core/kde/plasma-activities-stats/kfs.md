## About

Plasma Activities Stats is the library behind the desktop's lists of recent and frequent items.
The activity manager, kactivitymanagerd, keeps a record of what was used, when and in which
activity (a separate set of windows, files and widgets a person switches between). This library
turns that record into Qt models: the recent and frequent files and applications that Kickoff, the
task manager's jump lists, KRunner and Dolphin's `recentlyused:/` folder show.

It reads kactivitymanagerd's SQLite database directly, opened read-only through Qt's SQLite
driver. To forget an entry it asks the daemon, the background program that owns the record, over
D-Bus, the message bus that desktop programs talk over.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Tells the build not to process translations. Every KDE port
  passes it, so a later release that adds translations stays English-only with no change to the
  recipe (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  This release carries none, and CMake reports the variable as unused.
- `-D BUILD_QCH=OFF` — Builds no API documentation in Qt Help format. No port builds QCH.

## Notes

The database is written by [kactivitymanagerd](#port-kactivitymanagerd). That daemon is a session
port, built in a later phase than this `43_toolkits` library, so the library cannot name it in
`depends`, the recipe's list of the ports it needs. The `kde-plasma` meta port installs it. With
no database every model is empty.

The SQLite driver is the one built into [qt6-qtbase](#port-qt6-qtbase).
