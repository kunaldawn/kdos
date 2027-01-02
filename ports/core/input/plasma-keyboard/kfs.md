## About

Plasma's on-screen keyboard. At the login screen it is the input method; in a session you choose it
in place of [fcitx5](#port-fcitx5).

## Flags

- `-D PLASMA_KEYBOARD_SOUND_ENABLED=ON` — Upstream declares the option as `SOUNDS` and reads
  `SOUND`, so without this the Sound setting does nothing.
- `-D PLASMA_KEYBOARD_VIBRATION_ENABLED=OFF` — It needs feedbackd, which is not a port.

## Notes

It uses Qt's private headers, so rebuild it with every Qt release. The key sound also needs
[qt6-qtvirtualkeyboard](#port-qt6-qtvirtualkeyboard) built with Qt Multimedia; without it the
keyboard is silent.
