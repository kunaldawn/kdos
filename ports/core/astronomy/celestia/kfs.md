## About

Celestia is a real-time 3D space simulator. You fly from the planets of the solar system out to
the stars and galaxies, at any date, and it runs scripted tours.

The source is upstream's git tree at a fixed commit, one exact state of the project's code.
("Upstream" is the project that writes the software.) The package installs two programs over one
engine:

- `celestia-qt6` has the full interface, built with the Qt 6 toolkit;
- `celestia-sdl` is a lighter one built on SDL, with a Dear ImGui overlay.

The catalogues, textures and models it draws come from [celestia-content](#port-celestia-content).

## Flags

- `-D ENABLE_QT6=ON`, `-D ENABLE_SDL=ON` — Build both front ends, the Qt 6 interface and the SDL
  one. Upstream builds neither unless asked.
- `-D ENABLE_CELX=ON` — Build CELX, Celestia's scripting in the Lua language, which `.celx`
  scripts and add-ons use. It is on by default; the recipe names it so it cannot drop out.
- `-D CMAKE_DISABLE_FIND_PACKAGE_LuaJIT=ON` — Tell CMake not to look for LuaJIT. With CELX on,
  Celestia links LuaJIT whenever it finds it and the reference [lua](#port-lua) otherwise.
  `luajit` is a port too, so which one is linked would depend on whether it happened to be
  installed. This pins the build to `lua`, the one in `depends`.
- `-D ENABLE_FFMPEG=ON` — Video capture of the view, and video files as overlays, through
  [ffmpeg](#port-ffmpeg). Off upstream.
- `-D ENABLE_LIBAVIF=ON` — Read textures in the AVIF image format through
  [libavif](#port-libavif). Off upstream.
- `-D ENABLE_MINIAUDIO=ON` — Sound playback for scripts through miniaudio. It is a single-header
  library, one whose code is a single file, and it is compiled in from `thirdparty/miniaudio`.
  Off upstream.
- `-D ENABLE_SPICE=ON` — Read spacecraft and body trajectories from NAIF SPICE kernels, the data
  files that hold them, with the [cspice](#port-cspice) toolkit. The build then requires cspice.
  Off upstream.
- `-D ENABLE_NLS=OFF` — No translation of the interface through gettext, the usual library for
  translated messages. kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D ENABLE_TOOLS=OFF`, `-D ENABLE_TESTS=OFF` — Build neither the data-preparation tools nor
  the unit tests. Both are off upstream.
- `-D ENABLE_GLES=OFF` — Render through desktop OpenGL 3.3 core rather than OpenGL ES 3.0, the
  variant of the graphics interface made for embedded devices. This is upstream's default.

## Notes

A Wayland app id is the name a window announces to the desktop. `app-id.patch` gives every window
the app id of the desktop entry it is started from. A desktop entry is the `.desktop` file that
lists a program in the application menu.

- The Qt interface gets `space.celestiaproject.celestia_qt6`, set before the splash screen.
- The SDL interface gets `space.celestiaproject.celestia_sdl`, through the `SDL_APP_ID` hint.

KWin, the window manager, finds a Wayland window's icon only in the entry whose file name is its
app id. These two are the file names that upstream's entries and metainfo launchables use.
Unpatched, the Qt interface sets `celestia-qt6` only after the splash, and SDL takes the
executable's name.

A git submodule is another project's repository that a source tree points to at one commit.
`thirdparty/imgui` and `thirdparty/miniaudio` are submodules, and GitHub's archive of a commit
carries no git submodules. The recipe therefore fetches each one at the commit in `_imgui` and
`_miniaudio`, and `build.sh` copies them into place before the configure.

Those two must be the commits the Celestia tree at `_commit` pins for its submodules. A bump of
`_commit` moves them to whatever the new tree pins.

After the install, `build.sh`:

- removes `/usr/share/celestia/locale`, which holds only translations: the key lists
  (`controls_<lang>.txt`) and the start, demo and guide scripts (`*_<lang>.cel`). The system is
  English only;
- replaces the two DejaVu font faces upstream bundles in `/usr/share/celestia/fonts` with links to
  the ones [ttf-dejavu](#port-ttf-dejavu) compiles, so the package carries no font it did not build
  (see [what is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source));
- scales `celestia-logo.png` to a 128-pixel icon in `hicolor/128x128/apps` with ImageMagick.
  Upstream installs the logo only as `/usr/share/pixmaps/celestia.png`, at its own size;
- installs `kdos-celestia.xml`, which defines the file type `application/x-celestia-script` for
  `*.cel` and `*.celx`. Upstream's desktop entries claim that type, and without a definition in
  the shared MIME database, the system's list of file types, the claim resolves to nothing (see
  [desktop entries](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port));
- writes both desktop entries in place of upstream's, under upstream's file names, with
  `TryExec`, `StartupWMClass` and search keywords.

The two entries differ. The Qt one is named plain `Celestia` and keeps the script type with
`Exec=celestia-qt6 %f`. The SDL one, `Celestia (SDL)`, claims no type and passes no file, because
`celestia-sdl` reads no command-line argument. It also sets `Path=/usr/share/celestia`, the
directory the program is started in. `celestia-sdl` reads `celestia.cfg` from the working
directory before it changes into its data directory, so started anywhere else it stops on "Error
reading configuration file".
