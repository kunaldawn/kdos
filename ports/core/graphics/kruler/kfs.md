## About

KRuler is an on-screen ruler. It draws a translucent strip, horizontal or vertical, that measures
distances in pixels and shows the colour under its marker. You use it to check the layout of a
dialog or a page. Between uses it lives in the system tray, through
[kstatusnotifieritem](#port-kstatusnotifieritem).

## Flags

- `-D WITHOUT_X11=ON` — Leaves out the XCB code, the part that talks to an X11 display server.
  That code runs only when KRuler is on the X11 platform plugin, where it marks the window as an
  override window and adds the "native moving" and "always on top" settings page. KRuler on KDOS
  is a Wayland client, so the code would never run. Upstream looks for XCB as optional and compiles it in
  when the headers happen to be present, so the recipe turns it off by name.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes CMake require KDocTools instead of
  treating it as optional, as upstream does. KDocTools builds the handbook, the application's
  manual, and comes from [kdoctools](#port-kdoctools).
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

On Wayland a client cannot place its own window or keep it above others. KWin, the window
manager, decides where the ruler goes, and you move the ruler by dragging it like any window.
