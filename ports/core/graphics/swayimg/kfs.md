## About

swayimg shows images in a Wayland window, or on the bare console through DRM, and is scripted in
Lua. It is hidden from the menu and offered under Open With.

## Flags

- `-Dversion=$version` — The program would otherwise call itself 0.0.0.
- `-Dcompositor=disabled` — That code places the window in Sway and Hyprland only.
- `-Dexr=enabled` — With the other formats, makes a missing library an error; `auto` drops the
  format.
- `-Ddoc=false` — No Markdown documentation.
