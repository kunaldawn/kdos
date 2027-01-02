## About

Spectacle is Plasma's tool for screenshots and screen recording, and the Print key starts it. It
reads text in a shot through [tesseract](#port-tesseract).

## Flags

- `-D WITH_X11=OFF` — No capture code for an X11 session.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — Without [purpose](#port-purpose) the Share menu is
  left out.

## Notes

- KWin gives a screenshot only to the program its desktop entry names, `/usr/bin/spectacle`. From
  any other path every capture is refused.
- configure stops when [prison](#port-prison) was built without `PrisonScanner`.
- `build.sh` removes the systemd unit; D-Bus starts Spectacle without it.
