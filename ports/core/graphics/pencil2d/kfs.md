## About

Pencil2D is a program for hand-drawn 2D animation. It has bitmap and vector layers, onion
skinning, which shows neighbouring frames faintly behind the one you are drawing, and a sound
track. It is a qmake project built against Qt 6; qmake is Qt's own build tool.

## Flags

- `CONFIG+=NO_TESTS` — Drops the `tests` subproject from `pencil2d.pro`, so the unit tests are
  not compiled.
- `QMAKE_CFLAGS+="$CFLAGS"` — Appends the tree's C compiler flags to qmake's own on the command
  line. Qt 6's qmake reads no compiler flags from the environment, so this is how the tree's
  flags, and with them the reproducibility path maps, reach the build. `QMAKE_CXXFLAGS+=` and
  `QMAKE_LFLAGS+=` do the same for C++ and the link (see
  [qmake](../../../../docs/kdos/05-developer/writing-ports.md#qmake)).

## Patches

- `no-palette-mime-glob.patch` — Removes the `application/x-pencil2d-palette` type from `app/data/org.pencil2d.Pencil2D.xml`, the file that adds Pencil2D's file types to the MIME database, the system's list of file types. The palette type claims every `*.xml` file by a glob as long as `application/xml`'s, and a lookup by the longest suffix then hands any XML file to whichever of the two was compiled first. Palettes are opened from Pencil2D's own palette menu, which does not consult the MIME database.

## Notes

Movie and GIF export and import run the `ffmpeg` program found on `PATH` when you use the menu
entry. That is why [ffmpeg](#port-ffmpeg) is in `depends`; without it those entries fail with an
error.

`build.sh` writes the desktop entry over upstream's. The entry carries
`StartupWMClass=org.pencil2d.Pencil2D`, the Wayland app id `setDesktopFileName` sets, so the panel
ties the window to its launcher. Its two MIME types are Pencil2D's own project formats, from the
XML installed above.
