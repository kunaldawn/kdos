## About

Pioneer is an open-ended space game. You trade, take missions and fight across a procedurally
generated Milky Way, and your ship flies with Newtonian physics.

The port installs:

- the game, `pioneer`;
- its data, under `/usr/share/pioneer/data`;
- three tools upstream builds beside it, the system editor, the model compiler and the save-game
  dumper, as `pioneer-editor`, `pioneer-modelcompiler` and `pioneer-savegamedump`.

The game renders through OpenGL, a programming interface for 3D graphics. It uses SDL2 for its
window and OpenAL for sound.

## Flags

These are options to CMake, the build tool Pioneer uses. Its first step, configure, looks for the
libraries the program needs and decides what to build.

- `-DUSE_SYSTEM_LIBGLEW=ON` — Links the system [glew](#port-glew) in place of the copy in
  `contrib/glew`. GLEW is a library that finds out which OpenGL features the graphics driver
  offers. Under Wayland `glewInit()` returns `GLEW_ERROR_NO_GLX_DISPLAY`, and the renderer
  accepts that answer when SDL's video driver is `wayland` or `KMSDRM`. That check is compiled
  only when the GLEW header defines that error. The system header does and the bundled one does
  not, so with the bundled GLEW the renderer fails to start on a Wayland session.
- `-DCMAKE_IGNORE_PATH='/usr/lib/cmake/glew;/usr/lib64/cmake/glew;/lib/cmake/glew;/lib64/cmake/glew'` — Hides GLEW's own CMake package, so
  CMake's `FindGLEW` searches for the header and library itself. There are two reasons. First,
  upstream declares an empty `GLEW::GLEW` target before the search. GLEW's `glew-config.cmake`
  then finds a target of that name it did not create, and stops configure with an error. Second,
  even without that, `FindGLEW` taking a shared GLEW from the package reads its path only from
  the Windows import-library property and leaves `GLEW_LIBRARIES` empty. All four paths are named
  because `/lib`, `/lib64` and `/usr/lib64` are links to `/usr/lib`, and CMake reaches the
  package through any of them (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-DUSE_SYSTEM_LIBLUA=OFF` — Compiles the Lua in `contrib/lua`. Lua is a scripting language,
  and that copy is Lua 5.2, the version the game's scripts are written for. The tree's Lua ports
  are other versions.
- `-DUSE_SSE42=OFF` — Compiles without `-msse4.2 -mpopcnt`, the compiler flags that allow the
  SSE4.2 and POPCNT processor instructions. Upstream turns the option on for every x86 target. A
  processor without SSE4.2 then stops on the first such instruction rather than running more
  slowly.
- `-DWITH_DEVKEYS=OFF` — Leaves out the extra key bindings for developer functions, which are on
  by default.
- `-DBUILD_WITH_OPENAL=ON` — Builds the OpenAL sound backend on
  [openal-soft](#port-openal-soft). The game then picks it by default over its SDL one; the SDL
  backend is built either way. Because the option is named, a missing OpenAL stops configure
  instead of building a game with the SDL backend alone.
- `-DUSE_AVX2=OFF`, `-DWITH_OBJECTVIEWER=ON`, `-DREMOTE_LUA_REPL=OFF`, `-DPROFILER_ENABLED=OFF` —
  These are upstream's defaults, named in the recipe. In order, they give: no AVX2 code, the
  in-game object viewer built, no Lua console on a TCP port, and no built-in profiler.
- `-DPIONEER_DATA_DIR=/usr/share/pioneer/data`, `-DPIONEER_INSTALL_DATADIR=share/pioneer`,
  `-DPIONEER_INSTALL_BINDIR=bin` — The first is the path compiled into the game as the place its
  data is read from at run time. The other two say where the install puts the data and the
  programs. These are the values `cmake/InstallPioneer.cmake` derives on Linux when they are not
  given.

## Patches

- `musl-select.patch` — Adds `#include <sys/select.h>` to the bundled `contrib/nanosockets/nanosockets.h`, which uses `select()` and `fd_set`. musl, the C library KDOS uses, declares them only there; its socket headers do not include it.
- `cstdint.patch` — Adds `#include <cstdint>` to `src/DateTime.h`. That file uses the fixed-width integer types and includes only `<string>`, which does not declare them with the tree's libstdc++ (see [A standard header the source never includes](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-standard-header-the-source-never-includes)).

## Notes

**The tools are renamed.** Upstream installs the three tools as `editor`, `modelcompiler` and
`savegamedump`. The loop after the install gives each a `pioneer-` prefix.

**The models are compiled before the install.** `ninja build-data` runs before the install and is
not optional. It runs the model compiler, which the build has just produced, over
`data/models`. The compiler writes each ship and station model in the optimised `.sgm` form
beside its source. The install copies only `.sgm`, `.dds` and `.png` files from that directory,
so an install without the step carries no models at all.

**Only English strings are kept.** The game's strings are JSON files under `data/lang/<module>/`,
one per language. Every one but `en.json` is deleted after the install, because the image is
English only (see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
`build.sh` has to do this itself: the package's language rule matches message catalogs, the
usual format for translations, and does not reach these files.

**The desktop entry.** A desktop entry is the `.desktop` file that puts a program in the
application menu. Upstream's is replaced by one with `StartupWMClass=pioneer`. That is the Wayland
app_id, the name a window reports to the desktop, which SDL gives the window from the
executable's name. The PNG icons the entry names are upstream's.
