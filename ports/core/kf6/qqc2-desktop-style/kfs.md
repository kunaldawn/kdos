## About
The `org.kde.desktop` style makes a Qt Quick program look like the Qt Widgets programs beside it, with
the same buttons, fields and menus. System Settings' pages and every [kirigami](#port-kirigami)
application draw through it, and take their colours and icons from the theme through its plugin.

## Notes
The configure step drops [kiconthemes](#port-kiconthemes) and [kcolorscheme](#port-kcolorscheme)
without stopping when they are missing. Kirigami programs then ignore the icon theme's colouring and
the colour scheme, so keep both in `depends`.
