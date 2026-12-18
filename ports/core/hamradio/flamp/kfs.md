## About

flamp sends files by amateur radio to many stations at once, using the Amateur Multicast
Protocol. It cuts each file into numbered blocks, so a receiving station that missed some can
fill them in from later repeats. flamp transmits and receives through [fldigi](#port-fldigi),
which it reaches over XML-RPC, a protocol that lets one program call functions in another. It
is built on FLTK, a graphical toolkit.

## Flags

- `--with-flxmlrpc` — Link the [flxmlrpc](#port-flxmlrpc) port instead of the XML-RPC copy in
  `src/xmlrpcpp`, and fail the configure if the port is missing.

## Patches

- `x11-hints-on-x11-only.patch` — In `src/flamp.cxx`, make the Xlib calls that set the icon's transparency mask after the main window opens only when `fl_x11_display()` reports an open X11 display. FLTK chooses Wayland or X11 when the program starts, and under Wayland there is no X11 display: `fl_display` is NULL.

## Notes

Upstream's icon is an XPM and its desktop entry carries no window class, the name the desktop
uses to match a window to its entry. `build.sh` therefore converts the icon to a PNG in the
hicolor icon theme and replaces the entry with its own. FLTK takes the Wayland app id from the
main window's X class, `flamp`, so that is the class the new entry names.
