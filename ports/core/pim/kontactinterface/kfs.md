## About

Through this library a program becomes a page of [kontact](#port-kontact).

## Notes

- configure requires [libX11](#port-libX11) and has no switch for it, although the X11 code never
  runs on Wayland.
- It links Qt's private API. Rebuild it with every [qt6-qtbase](#port-qt6-qtbase) release.
