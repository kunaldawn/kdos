## About
flamp sends files by amateur radio to many stations at once. It numbers the blocks, so a station that
missed some gets them from a repeat. It transmits through [fldigi](#port-fldigi).

## Flags
- `--with-flxmlrpc` — The [flxmlrpc](#port-flxmlrpc) port, and not the copy in the source.

## Patches
- `x11-hints-on-x11-only.patch` — Sets the icon's mask only on X11. Under Wayland there is no X11 display, and the
  call would crash.

## Notes
Upstream's entry has no window class and an XPM icon, so the recipe writes its own, with the Wayland app
id `flamp`.
