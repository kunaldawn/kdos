## About

KConfig reads and writes the settings files of KDE programs, such as `~/.config/kdeglobals`. A
user's value overrides the system's, from `/etc/xdg` and the other `$XDG_CONFIG_DIRS`.
`kreadconfig6` and `kwriteconfig6` do the same from a shell. Nearly every KDE port depends on it.
