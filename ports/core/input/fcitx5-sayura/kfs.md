## About

fcitx5-sayura is the Sinhala engine for [fcitx5](#port-fcitx5), the program that turns keystrokes
into text a keyboard cannot type directly. It provides the Sayura phonetic method, in which a
Latin key types the Sinhala letter that sounds like it.

m17n-db's Sinhala methods, which [fcitx5-m17n](#port-fcitx5-m17n) offers, include another Sayura
layout and Wijesekara.

The port is a member of the `lang-in` group (`ports/groups`); see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods).

## Notes

The engine names the lowest fcitx5 it builds against (5.1.12 for 5.1.7).

kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
