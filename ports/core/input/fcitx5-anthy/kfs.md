## About

fcitx5-anthy is the Japanese engine for [fcitx5](#port-fcitx5), the program that turns keystrokes
into text a keyboard cannot type directly. It lets you type kana, the phonetic Japanese scripts,
and converts kana to kanji through [anthy-unicode](#port-anthy-unicode). It is one of the language
engines KDOS builds for the input method; see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods)
for how fcitx5 reaches applications. The build is upstream's CMake build with its tests off.

## Notes

CMake finds the Anthy library through its pkg-config file, which says where a library is. It
looks for `anthy-unicode.pc` first and falls back to the original Anthy's `anthy.pc`. Only
anthy-unicode is a port, so the engine always links it.

The engine is tied to fcitx5 in two ways:

- It asks for fcitx5's `TestFrontend` module with a `REQUIRED` `find_package`, whether or not its
  own tests are built. `REQUIRED` means the configure step stops when the module is missing. So
  the engine configures only against an fcitx5 built with `ENABLE_TESTING_ADDONS=On`, which
  [fcitx5](#port-fcitx5) is.
- It names the lowest fcitx5 version it builds against, so a new release of the engine can need a
  new fcitx5 first.

kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
