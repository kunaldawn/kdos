## About

The Sinhala engine for [fcitx5](#port-fcitx5): the Sayura phonetic method, in which a Latin key
types the Sinhala letter that sounds like it. m17n-db's Sinhala methods, which
[fcitx5-m17n](#port-fcitx5-m17n) offers, include another Sayura layout and Wijesekara. It is a
member of the `lang-in` group (`ports/groups`); see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods).

## Notes

It names the lowest fcitx5 it builds against (5.1.12 for 5.1.7). kpkg does not unpack a
`.tar.zst`, so `build.sh` unpacks the source archive itself.
