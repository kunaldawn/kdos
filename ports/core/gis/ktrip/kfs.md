## About

KTrip is a journey planner for public transport. It finds connections between two stops and
shows a stop's departures, with the operator's real-time data where it has any. The queries and
the operator list come from [kpublictransport](#port-kpublictransport), and the interface is
Kirigami.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Every search is a request to a transport operator's online service, made when the user
searches. Nothing is fetched in the background.

The configure step requires the QML modules as well as the libraries. QML is Qt's language for
writing user interfaces, and a QML module is loaded when the program runs.
`ecm_find_qmlmodule(... REQUIRED)` stops the configure step unless all of these are installed:

- `org.kde.coreaddons`;
- `org.kde.kirigami`;
- the kirigami-addons `dateandtime` and `formcard` modules;
- `org.kde.kpublictransport` with its `.ui` module.

The configure step also requires KF6 QQC2DesktopStyle on every platform but Android, so
[qqc2-desktop-style](#port-qqc2-desktop-style) is a build dependency here.

Some distributions pass `-DKF_IGNORE_PLATFORM_CHECK=ON` for this module. The project includes no
platform check for the flag to skip, so `build.sh` does not pass it.

`main.cpp` sets the desktop file name `org.kde.ktrip`. The Wayland app_id, the name a window
uses to identify its program, is therefore the name of upstream's desktop entry.
