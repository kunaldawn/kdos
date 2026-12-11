## About

qt5ct sets the appearance of Qt 5 programs. It is a Qt platform theme plugin, a small library
that Qt loads into each program to fit it to the desktop. This one applies a palette, widget
style, fonts and icon theme from `~/.config/qt5ct/qt5ct.conf`.

KDE's platform theme is built for Qt 6 only, so every Qt 5 program on KDOS (VLC, LMMS, Mumble,
Quassel and the rest) draws through this one.

A person with no `qt5ct.conf` of their own gets a copy of `/usr/share/kdos/xdg/qt5ct/qt5ct.conf`,
the bone accent, the first time a Qt 5 program starts. From then on `kdos theme` merges each
accent's palette into it.

## Flags

- `-DDISABLE_DBUS=OFF` — Keeps D-Bus support, which upstream describes as the global menu and the
  D-Bus tray icon implementation. D-Bus is the message bus desktop programs use to talk to each
  other. The switch links Qt 5's D-Bus and theme-support modules into the plugin. This is
  upstream's default, named so it stays on.

## Patches

- `kde-key.patch` — Makes the plugin answer the platform theme name `kde` as well as `qt5ct` and `qt6ct`: `Qt5CTPlatformThemePlugin::create()` in `src/qt5ct-qtplugin/main.cpp` accepts the key, and `qt5ct.json` lists it. The session exports `QT_QPA_PLATFORMTHEME=kde`, the environment variable that tells a Qt program which platform theme to load, and in a Qt 6 program that value loads KDE's platform theme. KDE's platform theme is built for Qt 6 only, and each Qt major version searches only its own plugin directory. With the patch a Qt 5 program therefore loads qt5ct under the same value, and the Qt 6 plugin is untouched.

`portal-reentry.patch` stops the plugin from loading itself without end. It makes `readSettings()`
in `src/qt5ct-qtplugin/qt5ctplatformtheme.cpp` load the dialog theme named by `standard_dialogs`
only in the outermost copy of the plugin, behind a `static bool loadingDialogs`.

KDOS's `qt5ct.conf` names `xdgdesktopportal`, so a Qt 5 program's Open and Save dialogs are the
file-chooser portal's, which is KDE's dialog. Qt's portal theme builds its own base theme from the
desktop's theme names. Under `XDG_CURRENT_DESKTOP=KDE` the first of those names is `kde`, which is
qt5ct itself under `kde-key.patch`. Without the guard, each qt5ct it loads loads another portal
theme, until the stack overflows and the program dies at start. The patch is to be offered
upstream.

## Notes

Upstream's desktop entry, the file that describes the program to the application menu, names the
theme icon `preferences-desktop-theme` and no `StartupWMClass`. The recipe supplies its own icon and
its own entry:

- It rasterises Breeze's 32-pixel `preferences-desktop-theme.svg`, read from the installed
  [breeze-icons](#port-breeze-icons) in the build root, into 32, 48, 64 and 128-pixel `hicolor`
  PNGs named `qt5ct`.
- It overwrites upstream's `qt5ct.desktop` with its own entry, which names that icon.

qt5ct sets its desktop file name to `qt5ct.desktop`, so its Wayland app id is `qt5ct`, which the
entry names in `StartupWMClass`.

The interface translations are compiled into the program by `lrelease` from
[qt5-qttools](#port-qt5-qttools), and the configure step reads Qt 5's plugin directory from the
`qtpaths` beside it. The configure step stops when it cannot find either.

The entry is `NoDisplay=true`, which keeps it out of application menus. The settings window edits
a file `kdos theme` rewrites on every accent change, so offering it in the menu offers a change
that does not last. `qt5ct` stays installed and runs by name; Kickoff, KRunner's application
search and Discover do not offer it.
