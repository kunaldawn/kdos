## About
Lokalize is KDE's tool for translators, for PO and XLIFF files, with a translation memory.

## Notes
Lokalize sets `QT_QPA_PLATFORM=xcb` itself, because its windows misbehave under Wayland (KDE bugs 424024
and 477704). So it always runs under Xwayland.

Translating an OpenDocument file needs translate-toolkit, which is not a port.
