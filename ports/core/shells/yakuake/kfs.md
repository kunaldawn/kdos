## About
A terminal that drops down from the top of the screen with F12. The terminal inside is
[konsole](#port-konsole)'s, loaded at run time, with Konsole's profiles and colours.

## Flags
- `-D WITH_X11=OFF` — Leave out the X11 code, which would need RandR and xcb-util. Yakuake runs on Wayland.
