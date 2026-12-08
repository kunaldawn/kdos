## About

qqc2-desktop-style makes a Qt Quick program look like a Qt Widgets program beside it. Qt has two
ways to build an interface, Qt Widgets and Qt Quick, and each draws its own buttons. This port is
the `org.kde.desktop` style of Qt Quick Controls 2. With it, buttons, fields, menus, scroll bars
and the rest are drawn by the Qt Widgets style in use, Breeze for one.

It also installs Kirigami's `org.kde.desktop` platform plugin. Through that plugin
[kirigami](#port-kirigami) takes its colours from the KDE colour scheme and its icons from the
icon theme.

Plasma's System Settings pages draw through it. So do the Kirigami applications in the tree,
[elisa](#port-elisa), [haruna](#port-haruna) and [kdeconnect](#port-kdeconnect) among them.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the program's text translated into one language, and
  `ecm_install_po_files_as_qm()` would compile each into a `.qm` file. The strings in the source
  are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Patches

`focusrect-hasfocus.patch` makes the keyboard focus of a Qt Quick check box or radio button
visible. Both controls draw their focus frame with the style's private `FocusRect` item, which is
shown while the control has the active focus. Upstream's item never sets the style item's
`hasFocus`, though, and Breeze draws a focus frame, the line under the label, only for an option
whose state has the focus. Unpatched, Tab moves the focus onto the control and no pixel changes.
A keyboard user of a System Settings page or the graphical installer then cannot tell which
option Space toggles. The patch binds `hasFocus` to the control's `activeFocus`, the same
condition that shows the item. It is to be offered upstream as a merge request against
`frameworks/qqc2-desktop-style`.

## Notes

The configure step, where CMake checks what the build needs, looks for KIconThemes, KColorScheme
and libX11 as optional parts:

- Without [kiconthemes](#port-kiconthemes), Kirigami's icons ignore the icon theme's colouring.
- Without [kcolorscheme](#port-kcolorscheme), its palette ignores the colour scheme.

All three are in `depends`, so all three are built in.

The configure also looks up the QML module `org.kde.sonnet`, the spell checking of text fields,
which [sonnet](#port-sonnet) installs.
