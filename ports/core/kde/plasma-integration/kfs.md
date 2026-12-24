## About

Plasma Integration makes every Qt 6 program look and behave like part of the Plasma desktop,
whether KDE wrote it or not. It is the Qt platform theme `kde`. A platform theme is a plugin that
Qt loads to take the desktop's look and its standard dialogs, and Qt loads this one when
`QT_QPA_PLATFORMTHEME=kde`.

Through it a program takes the colours, fonts, icon theme, widget style and dialogs from
`kdeglobals`, KDE's file of desktop-wide settings. That covers:

- KDE's file dialog in place of Qt's own (or the portal's, with
  `PLASMA_INTEGRATION_USE_PORTAL=1`);
- KDE's colour and message dialogs;
- the notification-area icon;
- the global menu;
- the Qt Quick Controls style.

Over Wayland it also tells KWin which colour scheme a window's title bar is to be drawn in.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Tells the build not to compile the translations of the dialogs.
  Every KDOS package is English-only, so the packaging rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_QT5=OFF` — Builds no Qt 5 platform theme. Upstream builds one by default, and the
  Qt 5 build needs KDE Frameworks 5, which are not ports. Qt 5 programs are themed through
  [qt5ct](#port-qt5ct).
- `-D BUILD_QT6=ON` — Builds the Qt 6 platform theme. This is upstream's default.
- `-D WITH_X11=ON` — Builds the X11 side of the platform theme, so a Qt program running on the
  xcb platform under Xwayland gets its style properties and the cursor theme too. With it the
  configure requires [libxcb](#port-libxcb), [libX11](#port-libX11) and
  [libXcursor](#port-libXcursor). It is upstream's default; the recipe names it so that those
  requirements stay in `depends`, its list of the ports it needs.
- `-D CMAKE_DISABLE_FIND_PACKAGE_FontHack=ON` — Skips the configure's check for Hack, the
  monospace face the theme falls back to at run time when `kdeglobals` names none. Hack is not a
  port. KDOS sets its monospace face, JetBrains Mono, as the `fixed` font in its `kdeglobals`
  defaults, so the fallback is never reached.

## Notes

The theme picks the Qt Quick Controls style for a program at start-up. Qt Quick Controls are the
buttons, lists and other controls of a Qt Quick (QML) interface, and a style decides how they are
drawn. The theme chooses:

- `org.kde.union` when the widget style is Union and [union](#port-union) is installed;
- `org.kde.desktop` from [qqc2-desktop-style](#port-qqc2-desktop-style) for a program with
  widgets;
- `org.kde.breeze` from [qqc2-breeze-style](#port-qqc2-breeze-style) for a Qt Quick program with
  no widgets.

The last two styles, qqc2-desktop-style and qqc2-breeze-style, are both in `depends`. Without
the second, a Qt Quick program with no widgets is left on Qt's own default style and does not look
like the rest of the desktop.

The configure, the step where CMake inspects the system before anything is compiled, looks for
three things the theme needs only at run time: Noto Sans, Noto Color Emoji and the KDE desktop
portal. It reports them in its summary, without changing what is built.

The two font checks look for a file at another distribution's path
(`share/fonts/google-noto/NotoSans-Regular.ttf` and
`share/fonts/google-noto-color-emoji-fonts/Noto-COLRv1.ttf`), so they report both fonts missing.
The fonts themselves come from [noto-fonts](#port-noto-fonts) and [noto-emoji](#port-noto-emoji),
both in `depends`. The emoji font is also what country-flag icons are drawn with.

The portal is [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde). It is a session port in the
phase `50_desktop`, which is built after this `43_toolkits` port, so this port cannot name it in
`depends`; the `kde-plasma` meta port installs it. The theme's "Open With" dialog is drawn by that
portal's backend, `org.freedesktop.impl.portal.desktop.kde`. Without it, a program that asks which
application to open a file with gets no dialog.
