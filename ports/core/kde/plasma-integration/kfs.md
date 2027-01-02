## About

Plasma Integration is the Qt 6 plugin that gives every Qt program Plasma's colours, fonts, icons and
file dialogs.

## Flags

- `-D BUILD_QT5=OFF` — no Qt 5 plugin, which needs KDE Frameworks 5; [qt5ct](#port-qt5ct) themes Qt 5
  programs.

## Notes

Keep [qqc2-breeze-style](#port-qqc2-breeze-style) and
[qqc2-desktop-style](#port-qqc2-desktop-style) in `depends`: without them a Qt Quick program has Qt's
own look.

The configure reports the Noto fonts missing because it looks at another distribution's paths. Ignore
it.
