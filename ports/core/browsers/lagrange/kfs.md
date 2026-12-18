## About

Lagrange is a browser for the small internet: Gemini, Gopher, Finger, Spartan and Nex. These are
simple network protocols, separate from the web, that carry mostly plain text. Lagrange draws its
own interface through SDL 3 ([sdl3](#port-sdl3)) and renders its text with FreeType, finding fonts
through fontconfig.

The package installs three programs built from the one source:

- `lagrange`, the windowed browser;
- `clagrange`, the same browser in a terminal, on ncurses;
- `gmget`, a command-line fetcher for Gemini URLs.

Lagrange builds two libraries from copies under `lib/`: its own utility library, the_Foundation,
and the terminal build's curses layer, sealcurses.

## Flags

- `-DENABLE_GUI=ON`, `-DENABLE_TUI=ON` — Build both the windowed and the terminal browser. The
  terminal one is off by default upstream.
- `-DENABLE_X11_XLIB=OFF` — Compile none of `src/platform/x11.c`, which calls Xlib directly when
  the window is on X11 (the `_NET_WM_DESKTOP` workspace hints and the `_GTK_THEME_VARIANT` dark
  title bar). SDL puts the window on Wayland here, and with this off the program links no libX11
  of its own.
- `-DENABLE_POPUP_MENUS=OFF` — Draw context menus inside the main window rather than opening
  each as a separate popup window, which upstream does by default.
- `-DENABLE_RESIZE_DRAW=OFF` — Do not force a redraw of the window during a resize. Upstream
  turns this on by default everywhere but Haiku and Android.
- `-DENABLE_FRIBIDI=ON`, `-DENABLE_FRIBIDI_BUILD=OFF`, `-DENABLE_HARFBUZZ=ON`,
  `-DENABLE_HARFBUZZ_MINIMAL=OFF` — Shape text with HarfBuzz and lay out bidirectional text, such
  as a line that mixes Arabic and English, with FriBidi. Both are the system's libraries
  ([harfbuzz](#port-harfbuzz), [fribidi](#port-fribidi)), found through pkg-config, rather than
  the copies under `lib/` that the `_BUILD` and `_MINIMAL` switches would compile. All four
  values are upstream's defaults.
- `-DENABLE_MPG123=ON`, `-DENABLE_OPUS=ON`, `-DENABLE_WEBP=ON`, `-DENABLE_JXL=ON` — Play MPEG and
  Opus audio and show WebP and JPEG XL images, through [mpg123](#port-mpg123),
  [opusfile](#port-opusfile), [libwebp](#port-libwebp) and [libjxl](#port-libjxl). Each is on by
  default and left out without an error when its library is not found. Naming the switch does not change
  that, so it is the library being in `depends` that puts each one in.
- `-DENABLE_STATIC=OFF` — Link the dependencies as shared libraries; upstream's default.
- `-DTFDN_ENABLE_WARN_ERROR=OFF` — Do not treat compiler warnings as errors. the_Foundation
  compiles with `-Werror` by default, so a warning the tree's compiler raises would stop the
  build.
- `-DTFDN_ENABLE_SSE41=OFF` — Do not compile for SSE 4.1, a set of processor instructions.
  the_Foundation's default is whether the build machine has SSE 4.1, and on adds `-msse4.1` to
  its compile lines, so the package would need that instruction set wherever it ran. KDOS ships
  no feature level above baseline x86-64 (see
  [`-march` measured per machine](../../../../docs/kdos/01-philosophy/decisions.md#-march-measured-per-machine-not-chosen-for-a-population)).

## Notes

Two entries in `depends` are there because of how the configure step behaves:

- `sdl3`, because configure builds the windowed program only when it finds SDL 3. When it does
  not, it leaves the program out with a status line, not an error.
- `zip`, because the build packs the interface's fonts, translations and help pages into
  `/usr/share/lagrange/resources.lgr`, which is a zip archive. Configure stops without it.

Upstream writes a desktop entry for `clagrange` named plain `clagrange`, with an absolute `Exec`
path and the same URL-scheme `MimeType=` list as the windowed browser's. `build.sh` writes over
it with three changes:

- The name is `Lagrange (terminal)`, so the menu does not show two rows a person cannot tell
  apart.
- `Exec` is bare, the program's name with no path.
- There is no `MimeType=`, so `gemini:` and the other schemes open in the windowed browser alone
  (see
  [desktop entries](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
