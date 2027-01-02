## About

Lagrange is a browser for Gemini, Gopher, Finger, Spartan and Nex. The port installs the windowed
`lagrange`, the terminal `clagrange` and the fetcher `gmget`.

## Flags

- `-DENABLE_TUI=ON` — Builds `clagrange`.
- `-DENABLE_X11_XLIB=OFF` — Links no libX11; SDL puts the window on Wayland.
- `-DENABLE_POPUP_MENUS=OFF` — Draws context menus inside the window.
- `-DENABLE_RESIZE_DRAW=OFF` — Forces no redraw during a resize.
- `-DTFDN_ENABLE_WARN_ERROR=OFF` — Removes the `-Werror` of its bundled the_Foundation.
- `-DTFDN_ENABLE_SSE41=OFF` — The default copies the build machine's SSE 4.1, and the package would
  then need it everywhere.

## Notes

- configure leaves out the windowed program, and each codec, when [sdl3](#port-sdl3) or the codec's
  library is missing. It gives no error, so all are in `depends`.
- `build.sh` replaces upstream's `clagrange` entry, which has the windowed browser's name and claims
  its URL schemes.
