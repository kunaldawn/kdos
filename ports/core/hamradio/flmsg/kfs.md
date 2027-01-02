## About
flmsg writes and reads the standard forms of amateur radio: the incident command forms, radiograms and
plain text. It sends them through [fldigi](#port-fldigi).

## Flags
- `--with-flxmlrpc` — The [flxmlrpc](#port-flxmlrpc) port, and not the copy in the source.

## Patches
- `x11-hints-on-x11-only.patch` — Sets the icon's mask only on X11. Under Wayland there is no X11 display, and the
  call would crash.
- `font-browser-pthread.patch` — Includes `<pthread.h>`, which the file uses and never includes.

## Notes
Upstream's entry has no window class and an XPM icon, so the recipe writes its own, with the Wayland app
id `flmsg`.
