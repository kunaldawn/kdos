## About

KStatusNotifierItem puts a program's icon in the system tray, over D-Bus.
[konversation](#port-konversation), [kdeconnect](#port-kdeconnect), [kmix](#port-kmix) and
[spectacle](#port-spectacle) use it, and [plasma-workspace](#port-plasma-workspace) shows the icons.

## Notes

Without [libX11](#port-libX11), a program under Xwayland that was hidden to the tray comes back on
the wrong virtual desktop.
