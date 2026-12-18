## About

fcitx5-hangul is the Korean engine for [fcitx5](#port-fcitx5), the program that turns keystrokes
into text a keyboard cannot type directly. It types Hangul, the Korean alphabet, on the Korean
keyboard layouts, and converts to Hanja, the Chinese characters used in Korean. Both go through
[libhangul](#port-libhangul). It is one of the language engines KDOS builds for the input method;
see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods)
for how fcitx5 reaches applications. The build is upstream's CMake build with its tests off.

## Notes

The engine is tied to two other ports, fcitx5 and libhangul, in three ways:

- It asks for fcitx5's `TestFrontend` module with a `REQUIRED` `find_package`, whether or not its
  own tests are built. `REQUIRED` means the configure step stops when the module is missing. So
  the engine configures only against an fcitx5 built with `ENABLE_TESTING_ADDONS=On`, which
  [fcitx5](#port-fcitx5) is.
- It names the lowest fcitx5 version it builds against, so a new release of the engine can need a
  new fcitx5 first.
- It reads libhangul's version from pkg-config. When the library is new enough, the engine
  compiles against the newer libhangul interface, so a libhangul update can change the code this
  port compiles.

kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
