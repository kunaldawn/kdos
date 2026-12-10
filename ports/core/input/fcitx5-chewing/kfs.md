## About

The Chewing engine for [fcitx5](#port-fcitx5), over [libchewing](#port-libchewing): Traditional
Chinese typed by Zhuyin (Bopomofo), with the standard, Hsu, ETen and other keyboard layouts.
The port belongs to no group: `sudo kdos update install fcitx5-chewing` adds it, and the Input
Method page of System Settings then lists **Chewing**. See
[Input methods](../../../../docs/kfs/16-wiki/input-methods.md).

## Flags

- `-D ENABLE_TEST=Off` — no tests.

## Notes

The engine asks for fcitx5's `TestFrontend` module with a `REQUIRED` `find_package` whatever
`ENABLE_TEST` says, so it configures only against an fcitx5 built with
`ENABLE_TESTING_ADDONS=On`, which [fcitx5](#port-fcitx5) is. kpkg does not unpack a `.tar.zst`,
so `build.sh` unpacks the source archive itself.
