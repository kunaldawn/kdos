## About

Kubrick is a Rubik's Cube game drawn in 3D. It offers cubes, bricks and mats of any size up to
6×6×6. Its preset puzzles come at several levels, from a 2×2×1 mat to a 6×6×6 cube, a 6×3×2 brick
and a 6×4×1 mat. You turn them with the pointer or the keyboard. The game shows demonstrations of
patterns and solution moves, and every move can be undone back to the start. It is a Qt 6 and KDE
Frameworks application built on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. The English-only rule that applies to every package would
  remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Stops the configure step from looking for 7-Zip, so
  the theme's SVG is compressed to SVGZ with gzip, never with 7-Zip. Upstream takes 7-Zip whenever
  it finds one, and [7zip](#port-7zip) is in the build root from `41_system` on, so the tool would
  follow whatever happens to be installed. With 7-Zip refused, the build runs `gzip -9 -n`.
  Upstream then requires gzip, and that command stores no file name or time stamp in the output.
  [gzip](#port-gzip) is in `depends`.

## Notes

The cube is drawn with desktop OpenGL, the 3-D drawing interface, in a `QOpenGLWidget`. The
program links `OpenGL::GL` through [libglvnd](#port-libglvnd) and `OpenGL::GLU` from
[glu](#port-glu). The top-level configure does not name glu, but the program's link line does:
without glu the generate step stops at an unknown `OpenGL::GLU` target. [mesa](#port-mesa) is the
driver libglvnd dispatches to at run time.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule then removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.kubrick.desktop`. Plasma matches a window to its entry by the window's Wayland app id.
`KAboutData`, the KDE class in which a program describes itself, derives that id,
`org.kde.kubrick`, from the component name and the `apps.kde.org` home page. The id is therefore
the entry's file name, and Plasma pairs the window with the entry without a `StartupWMClass`.
