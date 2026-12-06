## About

The Vietnamese engine for [fcitx5](#port-fcitx5), over the Unikey core it carries: Telex, VNI,
VIQR and their variants, in Unicode or the legacy Vietnamese charsets, with a macro table that
expands abbreviations as they are typed. The port belongs to no group:
`sudo kdos update install fcitx5-unikey` adds it, and the Input Method page of System Settings
then lists **Unikey**.

## Flags

- `-D ENABLE_QT=On` — Builds the macro and keymap editors, the windows the Input Method page
  opens from Unikey's settings, with Qt 6 and [fcitx5-qt](#port-fcitx5-qt)'s widget add-ons.
- `-D ENABLE_TEST=Off` — No tests.

## Notes

The engine asks for fcitx5's `TestFrontend` module with a `REQUIRED` `find_package` whatever
`ENABLE_TEST` says, so it configures only against an fcitx5 built with
`ENABLE_TESTING_ADDONS=On`, and it names the lowest fcitx5 it builds against (5.1.13 for 5.1.13).
kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
