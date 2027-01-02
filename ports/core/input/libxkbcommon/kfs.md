## About

libxkbcommon works out what each key means. [KWin](#port-kwin), Qt, GTK and the browsers use it.

## Flags

- `-Denable-x11=true` — Build `libxkbcommon-x11`, which Qt needs for programs under Xwayland.

## Notes

- **[xkeyboard-config](#port-xkeyboard-config) must be installed first.** The path to its layouts is
  compiled in. When configure does not find them, it takes the old X11 path without an error, and
  KWin falls back to the US layout, on the lock screen too.
- **[kbd](#port-kbd) uses this port,** which is why kbd is in `42_graphics`.
