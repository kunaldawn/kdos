## About

Breeze is KDE's icon theme: the pictures a KDE program shows on its buttons, in its menus and for
files. The port installs it twice from one set of SVGs (vector image files): `breeze` for light
colour schemes, and `breeze-dark`, whose symbolic icons are recoloured for dark ones.

The port also builds `KF6BreezeIcons`, a small library that carries the whole light theme as a
compiled Qt resource, which means the icons are stored inside the library file itself. A program
that links it, as every program linking [kiconthemes](#port-kiconthemes) does, has Breeze to fall
back on whatever theme is installed.

In KDOS, [plasma-integration](#port-plasma-integration) and the KDE applications in the tree name
it in `depends`.

## Flags

- `-D WITH_ICON_GENERATION=ON` — Generates the 24×24 icons from the 22×22 ones, by padding each
  SVG with `tools/generate-24px-versions.py`, and installs them in both themes. This is upstream's
  default. With it on, the configure step requires a Python 3 interpreter, and the script imports
  `lxml`, which is why [python3](#port-python3) and [python3-lxml](#port-python3-lxml) are in
  `depends`.
- `-D BINARY_ICONS_RESOURCE=OFF` — Installs no `breeze-icons.rcc`, a binary Qt resource of the
  whole theme that upstream keeps for programs that load it at run time. Nothing in the tree reads
  it, and it would add the theme a second time to the package. This is upstream's default. The
  recipe names it so that it cannot change unnoticed.
- `-D WITH_ICONS_LIBRARY=ON` — Builds `KF6BreezeIcons` and its CMake package, the files that let
  another build find the library. This is upstream's default, and
  [kiconthemes](#port-kiconthemes), built with `-D USE_BreezeIcons=ON`, requires the package.
