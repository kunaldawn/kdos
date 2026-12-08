## About

fcitx5-unikey is the Vietnamese engine for [fcitx5](#port-fcitx5), the program that lets you type
text your keyboard has no keys for. It is built on the Unikey core, which the source carries. You
can type with Telex, VNI, VIQR and their variants, in Unicode or the legacy Vietnamese charsets.
A macro table expands abbreviations as you type them.

The port belongs to no group, so you add it yourself with
`sudo kdos update install fcitx5-unikey`. The Input Method page of System Settings then lists
**Unikey**.

## Flags

- `-D ENABLE_QT=On` — Builds the macro and keymap editors, the windows the Input Method page
  opens from Unikey's settings, with Qt 6 and [fcitx5-qt](#port-fcitx5-qt)'s widget add-ons.
- `-D ENABLE_TEST=Off` — Builds no tests.

## Notes

The engine asks for fcitx5's `TestFrontend` module with a `REQUIRED` `find_package`, a CMake
check that stops the configure step when the module is missing. It does this whatever
`ENABLE_TEST` says, so the engine configures only against an fcitx5 built with
`ENABLE_TESTING_ADDONS=On`.

The engine also names the lowest fcitx5 it builds against (5.1.13 for 5.1.13).

kpkg, the KDOS package manager, does not unpack a `.tar.zst`, so `build.sh` unpacks the source
archive itself.
