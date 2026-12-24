## About

Breeze is the default look of KDE software, and the base of KDOS's own. The port installs:

- the Breeze widget style for Qt 6 applications, which decides how their buttons, menus and other
  widgets are drawn, and its settings page;
- the Breeze window decoration, which KWin, Plasma's window manager, draws title bars with;
- the Breeze Classic, Breeze Light and Breeze Dark colour schemes;
- the two cursor themes, `breeze_cursors` and `Breeze_Light`, with `kcursorgen`;
- the `Next` wallpaper.

KDOS does not replace the window decoration. It uses this one, squared and outlined in the accent
through two options its patch adds and KDOS's configuration turns on. KDOS's cursor is
`breeze_cursors` for every accent.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations of the style's and the
  decoration's settings. The package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_QT5=OFF` — Builds no Qt 5 widget style. Upstream builds one by default, and the Qt 5
  build needs KDE Frameworks 5, which are not ports. Qt 5 applications are themed through
  [qt5ct](#port-qt5ct) instead.
- `-D BUILD_QT6=ON` — Builds the Qt 6 style, the decoration and the wallpaper. This is upstream's
  default.
- `-D BUILD_WITH_QTQUICK=ON` — Lets the style's window manager start a window move from an empty
  area of a Qt Quick window, as it does for widgets. It needs
  [qt6-qtdeclarative](#port-qt6-qtdeclarative), the port that provides Qt Quick.
- `-D BUILD_CURSOR=ON` — Installs the two cursor themes and builds `kcursorgen`. The Breeze global
  theme names `breeze_cursors` as its cursor, and kde-gtk-config hands the same name to GTK
  programs. Without the switch both fall back to whatever cursor theme the image has.
- `-D WITH_DECORATIONS=ON` — Builds the Breeze window decoration plugin and its settings page,
  against [kdecoration](#port-kdecoration). KWin uses Breeze when no decoration is configured.
- `-D WITH_WALLPAPERS=ON` — Installs the `Next` wallpaper. It is the last fallback of Plasma's
  default-wallpaper lookup, so a wallpaper setting that names a package which is not installed
  shows `Next` rather than a blank desktop.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6FrameworkIntegration=ON` — Makes
  [frameworkintegration](#port-frameworkintegration) a requirement. Upstream looks for it
  as optional. Without it the style derives from `QCommonStyle` instead of KStyle and loses the KDE
  style extensions, such as the capacity bar Dolphin draws for free disk space.

## Patches

`sandbox-badge.patch` marks a sandboxed window in its title bar. It draws a small box before the
caption of a window whose client is sandboxed, in the caption's own colour. The box's width is
taken out of the caption's, so the two never overlap whatever the title alignment. The engine's
state picks the drawing. A confined KDOS box (`+private`) or any other sandbox gets a solid box. A
box that could reach past its tag (`+tagged`) gets a dashed one. An engine that reports none of
its boundary held (`+unconfined`) gets a warning triangle.

The patch reads `isSandboxed()` and `sandboxEngine()` from the [kdecoration](#port-kdecoration)
patch of the same name. It does not compile without that patch, and is proposed upstream with it.

`square-corners.patch` adds two `[Common]` keys to `breezerc`, Breeze's configuration file. Both
are off unless set, so Breeze without them draws as upstream does.

The first, `SquareCorners=true`, sets the decoration's corner radius to zero. That squares the
title bar, the frame, the outline and the shadow together. Upstream's `RoundedCorners` only rounds
or squares the bottom corners of a borderless window; the title bar's top corners keep their
radius whatever it says.

The second, `OutlineHighlight=true`, draws the active window's one-pixel outline in the link
colour of the window's palette. That colour is the accent of every KDOS scheme and of a box's
forced scheme. The patch does not use the selection colour, because a dark accent's selection is
the accent darkened until text reads on it. QPalette, Qt's set of colours for a window, carries
no focus colour, so the link is the one palette role a scheme holds at its accent. Upstream's
outline is a mix of the frame and text colours, which no colour-scheme key can make the accent;
an inactive window keeps that mix.

KDOS's `/usr/share/kdos/xdg/breezerc` turns both on. The patch is applied after
`sandbox-badge.patch`, whose hunks it is cut against, and is to be offered upstream to
[Breeze](https://invent.kde.org/plasma/breeze) as two options of the decoration.

`button-focus-outline.patch` changes the colour of the outline around a button that has keyboard
focus. It outlines a focused push button, tool button or combo box in the colour scheme's
`DecorationFocus`, the colour the style already gives the focus frame of a line edit, check box
or slider. Upstream outlines a focused button in `Highlight`, the selection background, as it
does a hovered or pressed one. A dark KDOS accent's selection is the accent darkened until text
reads on it, so that ring sits at about 1.6:1 against the resting frame, where `DecorationFocus`
is the accent itself. Hover and press keep `Highlight`.

The outline fades on the hover animation, which runs for hover, focus and press alike and cannot
say which of them is ending. The patch therefore also has push and tool buttons drive the style's
pressed animation from keyboard focus alone. While that animation fades out, the ring fades from
`DecorationFocus` to the resting frame, where it would otherwise drop to `Highlight` on the first
frame. The patch is to be offered upstream to [Breeze](https://invent.kde.org/plasma/breeze).

## Notes

The cursors ship in the source as finished XCursor files, the cursor format of the X Window
System, with the SVGs they were drawn from in `cursors_scalable`. The install copies both. Nothing
renders a cursor at build time, so the cursor themes need no tool beyond the build.

`kcursorgen` is installed beside them. It turns an SVG cursor theme into XCursor files at the
sizes and scales it is given, for programs that read only XCursor.

The decoration plugin and the style both link `libbreezecommon6`, and the decoration is a
KDecoration3 plugin. It is therefore rebuilt with every Plasma release, together with
[kdecoration](#port-kdecoration) and kwin.

The QtCurve preset `Breeze.qtcurve` is installed under `/usr/share/QtCurve`, where only the QtCurve
style reads it; QtCurve is not a port.
