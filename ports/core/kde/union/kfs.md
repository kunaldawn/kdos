## About

Union is the style engine KDE is moving Plasma and its applications to. A style engine decides
how buttons, sliders and other controls are drawn. Union takes one description of how controls
look, written as CSS, and draws it through three outputs:

- a Qt Widgets style (`Union`);
- a Qt Quick Controls style (`org.kde.union`);
- a Kirigami platform plugin.

A plugin reads the CSS. It parses it with [cxx-rust-cssparser](#port-cxx-rust-cssparser), a C++
wrapper around the Rust `cssparser` crate. The colours and icons come from the Plasma colour
scheme and icon theme through KDE Frameworks.

Union's styles are installed under `/usr/share/union`. The one shipped, `breeze`, reproduces
Breeze, with mobile and right-to-left variants.

[plasma-workspace](#port-plasma-workspace) requires Union at configure time, and KDOS builds it
for that reason. KDOS leaves the widget style on Breeze. Union is marked "In Development", its
theme entry is hidden from the Application Style page, and its style format changes between
Plasma releases, so no KDOS style is written for it yet (see
[There is no KDOS widget style](../../../../docs/kdos/06-reference/known-gaps.md#there-is-no-kdos-widget-style)).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Tells the build to skip translations. Every KDE port passes it,
  so a later release that adds translations stays English-only with no change to the recipe (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  This release carries none, and CMake reports the variable as unused.
- `-D BUILD_TOOLS=OFF` — Leaves out `ruleinspector` and `styletool`, two programs for people
  writing Union styles. Upstream builds them by default.
- `-D BUILD_EXAMPLES=OFF` — Leaves out the two example programs, `gallery` and `widgetsgallery`.
  This is upstream's default.
- `-D BUILD_WITH_KDEFRAMEWORKS=ON` — With `-D BUILD_PLATFORM_PLASMA=ON`: reads the colour scheme,
  icon theme and Plasma settings through KDE Frameworks, and builds the Plasma platform plugin.
  Without them Union draws with fixed colours and ignores the desktop's settings.
- `-D BUILD_INPUT_CSS=ON` — Builds the CSS input plugin. Every shipped style is written in CSS,
  so they all need it.
- `-D BUILD_INPUT_PLASMASVG=OFF` — Leaves out the input that reads a Plasma SVG theme. It needs
  rapidyaml, which is not a port, and no shipped style uses it. This is upstream's default.
- `-D BUILD_OUTPUT_QTQUICK=ON` — With `-D BUILD_OUTPUT_KIRIGAMI=ON` and
  `-D BUILD_OUTPUT_QTWIDGETS=ON`: builds all three outputs. These are upstream's defaults. The
  recipe names them so that each dependency they bring stays in `depends`. The Qt Quick output
  compiles its shaders with [qt6-qtshadertools](#port-qt6-qtshadertools).

## Notes

[plasma-integration](#port-plasma-integration)'s platform theme switches Qt Quick programs to the
`org.kde.union` style only when the widget style in `kdeglobals` is `union`. KDOS's default is
Breeze, so nothing on the desktop draws with Union until somebody selects it.
