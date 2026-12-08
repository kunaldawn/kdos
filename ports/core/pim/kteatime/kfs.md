## About

KTeaTime is a tea timer. It sits in the system tray, the row of small icons on the panel. You pick
a tea from a list of steeping times. When the time is up, KTeaTime raises a notification through
[knotifications](#port-knotifications) and changes its tray icon. You can edit the teas and their
times.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure step stop if
  [kdoctools](#port-kdoctools) is missing. Upstream looks for it as optional and builds the
  handbook, the application's manual, only when it is found.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS packages keep
  English only, and that package-wide rule would remove the translations anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

KTeaTime has no window of its own. It needs a tray that hosts StatusNotifierItem icons, and the
Plasma panel is such a tray. StatusNotifierItem is the freedesktop protocol a program uses to
publish its tray icon. Without such a tray, KTeaTime runs with nothing on screen.
