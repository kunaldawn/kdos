## About
Sideband sends messages, calls and positions over Reticulum, a mesh network that runs on LoRa and packet
radio as well as IP. It is a Python program drawn with Kivy.

## Flags
- `--prefix=$_home` — Puts Sideband and the four packages that only it uses in `/usr/lib/sideband`, away from
  other ports' copies.

## Notes
- **The `test` on `label.kv`.** Without `setup-kv-glob.patch` no widget rules are installed, and Sideband
  exits at start.
- **Resolve `platlib` with both `base` and `platbase`.** With `base` alone it is the live system's
  directory, and the `rm` beside it deletes outside `$PKG`.
- **LXST's source has Windows and macOS libraries**, which are removed. Opus calls then need
  [opus](#port-opus).
- **The launcher sets `SDL_APP_ID`.** Otherwise the app id is the Python interpreter's name.
- **LXST is a second `source =`**, not in the vendor bundle. Sideband also declares materialyoucolor and
  beautifulsoup4, which it never imports.
