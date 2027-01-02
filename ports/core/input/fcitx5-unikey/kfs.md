## About

Vietnamese input for [fcitx5](#port-fcitx5): Telex, VNI and VIQR. It is in no group, so you install
it by name.

## Flags

- `-D ENABLE_QT=On` — Build the macro and keymap editors with [fcitx5-qt](#port-fcitx5-qt).

## Notes

The engine needs an fcitx5 built with `ENABLE_TESTING_ADDONS=On`, even with its own tests off. It
also names the oldest fcitx5 it accepts, so update that port first.
