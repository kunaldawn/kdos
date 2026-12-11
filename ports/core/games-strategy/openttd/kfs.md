## About

[OpenTTD]{.idx} is an open-source engine for Transport Tycoon Deluxe. You build rail, road, air
and sea networks and run a transport company over a century of play. You can play alone, against
AI companies or with others over the network.

The engine needs base sets of graphics, sounds and music to start. The free ones are the
[openttd-opengfx](#port-openttd-opengfx), [openttd-opensfx](#port-openttd-opensfx) and
[openttd-openmsx](#port-openttd-openmsx) ports. They are in this port's `depends`, so the game
runs without the original game's files.

## Flags

These are options to CMake, the build tool OpenTTD uses. Its first step, configure, looks for the
libraries the program can use and decides what to build.

- `-DCMAKE_INSTALL_BINDIR=bin` — installs `openttd` into `/usr/bin`. Upstream sets its own
  default, `games`, which would put it in `/usr/games`.
- `-DCMAKE_INSTALL_DATADIR=share/games` — together with `-DOPTION_INSTALL_FHS=ON`, gives the FHS
  layout, the standard arrangement of directories on a Linux system. The data goes in
  `/usr/share/games/openttd`, which is where the base-set ports install. `share/games` is
  upstream's own default and FHS is its default on Linux; the recipe names both.
- `-DOPTION_DEDICATED=OFF` — builds the game with its interface, not a dedicated server only.
  This is upstream's default, named.
- `-DOPTION_USE_ASSERTS=OFF` — builds without assertions, the internal checks that stop the
  program when one fails. Upstream recommends this for a stable release. This is its default,
  named.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Allegro=ON` — together with the same switch for
  `unofficial-breakpad`, `Grfcodec` and `Doxygen`, tells CMake never to look for these four.
  Allegro is an alternative video and sound backend. Breakpad is a crash reporter. grfcodec and
  nforenum would rebuild the engine's own `openttd.grf` and `orig_extra.grf` from their sources
  instead of using the prebuilt ones in the release. Doxygen adds a target for the source
  documentation. None of the first three is a port. The switches keep the build from changing
  when one appears in the build root.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_SDL2=ON` — together with the same switch for `Freetype`,
  `Fontconfig`, `Harfbuzz`, `ICU`, `Fluidsynth`, `OpusFile`, `PNG`, `ZLIB`, `LibLZMA`, `LZO`,
  `CURL` and `OpenGL`, makes each of those lookups required. Upstream looks for every one of them
  as optional and builds without the feature when the library is missing. With the switch, a
  missing library stops the build instead. The features are: the SDL2 video driver, scalable
  fonts and their lookup, text shaping and line breaking for complex scripts, MIDI music through
  [fluidsynth](#port-fluidsynth), Opus sound files, PNG screenshots and heightmaps, the zlib, LZMA
  and LZO save-game formats, HTTP for downloads from the online content service, and OpenGL
  drawing.
- `-DCURL_NO_CURL_CMAKE=ON` — keeps CMake's FindCURL from first looking for a `CURLConfig.cmake`,
  a file the tree's curl does not install. With the lookup required, that search would itself
  fail the configure (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-DCMAKE_EXE_LINKER_FLAGS` — set to the tree's `LDFLAGS` plus `-Wl,-z,stack-size=1048576`. The
  stack is the memory a thread uses for its function calls.
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, gives a
  new thread 128 KiB of stack unless the executable asks for more. OpenTTD runs its game loop,
  with the pathfinders and the AI and game scripts, on a thread of its own (`ottd:game`), which
  needs more than that. The linker flag records a 1 MiB request in the program.

## Patches

- `fix-segfault.patch` — From upstream pull request 15962. In `src/gfx_layout_icu.cpp`, keeps the `icu::UnicodeString` handed to the ICU line-break iterator in a named variable instead of a temporary. The iterator keeps a reference to the text. A temporary is destroyed at the end of the statement, before the iterator reads it, so laying out a line that needs breaking could crash.
- `musl-getrandom.patch` — In `src/core/random_func.cpp`, takes `getrandom()`, the call that asks the kernel for strong random numbers, from `<sys/random.h>` on any Linux, rather than only when `__GLIBC__` says glibc 2.25 or later. musl defines no `__GLIBC__`, so unpatched the game falls back to its own non-cryptographic random generator and warns that no strong one is available.
- `no-survey.patch` — In `src/network/network_survey.h`, makes `IsSurveyPossible()` return `false`. That removes the opt-in usage survey, its settings button and the question about it the first time the main menu opens, so the program never offers to send a survey report.

## Notes

`build.sh` deletes every language file under `/usr/share/games/openttd/lang` except the English
ones. OpenTTD's `.lng` files are its translations. KDOS ships English only, but kpkg's
[language prune](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy),
the step that removes translations from a package, does not recognise this format. With the files
gone, the in-game list offers English alone, and a configuration that names another language
falls back to English.

A desktop entry is the `.desktop` file that puts a program in the application menu. Upstream's
carries no window class, so `build.sh` writes its own over it with `StartupWMClass=openttd`. That
value is the window's Wayland app id, the name the window reports to the desktop, and it is the
program's name.
