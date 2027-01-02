## About

qt5ct gives Qt 5 programs their colours, style, fonts and icons, because KDE's own theme plugin is
built for Qt 6 only. `kdos theme` writes each accent into `~/.config/qt5ct/qt5ct.conf`.

## Patches

- `kde-key.patch` — Makes the plugin answer to the name `kde` too, which the session's `QT_QPA_PLATFORMTHEME` gives; without it Qt 5 programs load no theme.

## Notes

`kde-key.patch` needs `portal-reentry.patch`. KDOS's `qt5ct.conf` takes its file dialogs from the
desktop portal, whose theme loads `kde`, which is qt5ct again. Without the guard, every Qt 5 program
overflows its stack at start.

`build.sh` writes its own desktop entry. It is `NoDisplay=true`, because `kdos theme` rewrites the
file the window edits. Its icon is drawn from [breeze-icons](#port-breeze-icons).
