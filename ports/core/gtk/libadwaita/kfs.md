## About
libadwaita gives [gtk4](#port-gtk4) applications GNOME's look: its stylesheet, widgets that fit a narrow
window, dialogs, and the switch between light and dark.

## Flags
- `--wrap-mode=nodownload` — Without it a missing GTK 4 would be cloned and built inside this port.

## Notes
Python and JavaScript applications load its typelib, so introspection stays `enabled`. Upstream's `auto`
drops it without a word.
