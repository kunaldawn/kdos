## About

Horizon EDA is a program for designing printed circuit boards. It covers schematic capture (drawing
the circuit diagram), board layout, and export to Gerber, ODB++, PDF and STEP.

Its parts live in a pool. Every unit, symbol, package and part in the pool has a unique identity,
so a project refers to a part by that identity and not by a library path.

The port installs two programs. `horizon-eda` is the pool and project manager that opens the
editors; `horizon-imp` is the editor program itself. The 3D board view reads STEP models through
[opencascade](#port-opencascade).

## Notes

The podofo port is a 1.x release, and Horizon's PDF export is written against the older podofo
interface. `podofo-1.patch` is upstream's commit that compiles it against both.

`app-id.patch` sets the program name to `org.horizon_eda.HorizonEDA` in the project manager and
the editor alike. GTK gives a window its program name as its Wayland app id, the name by which the
desktop identifies the window. The same name is the entry's file name, its `StartupWMClass` and
the metainfo's launchable. Upstream sets `horizon-eda` in the editor and leaves the manager on its
executable's name. KWin finds a Wayland window's icon only in the entry whose file name is its app
id, so both programs need the one name. The patch is to be offered upstream.

The build has no option file, so the project defines no flags of its own for `build.sh` to pass.
Every dependency is found by pkg-config, the tool that tells a build where an installed library
is. OpenCASCADE is the exception: it is found through its CMake package, which is why
[cmake](#port-cmake) is in `depends` of a meson build.

3D mouse support compiles in only when [libspnav](#port-libspnav) is found, and the build says
nothing when it is absent. The last line of `build.sh` therefore fails the build unless
`HAVE_SPNAV` reached the compile commands.

The parts pool is not part of the package. The project manager downloads one from its pools
window, so on a machine with no network it has no pool until one is copied in.
