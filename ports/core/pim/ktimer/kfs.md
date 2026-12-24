## About

KTimer runs jobs after a delay. Each job is a countdown and a command. When the time is up, KTimer
runs the command through [kio](#port-kio), or raises a notification when no command is given. Jobs
can loop and be chained, and the window hides to the system tray, the row of small icons on the
panel.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure step stop if
  [kdoctools](#port-kdoctools) is missing. Upstream looks for it as optional and builds the
  handbook, the application's manual, only when it is found.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS packages keep
  English only, and that package-wide rule would remove the translations anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

A job's command is whatever you type, and it runs under your own user account. KTimer adds nothing
to it.
