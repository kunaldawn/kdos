## About

fcitx5 is KDOS's [input method]{.idx}. [KWin](#port-kwin) starts it; see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods).

## Flags

- `-D ENABLE_TESTING_ADDONS=On` — The language engines do not configure without it.
- `-D ENABLE_XDGAUTOSTART=Off` — An autostart entry would start a second copy.
- `-D ENABLE_X11=Off` — X11 programs get no input method, except GTK ones through
  [fcitx5-gtk](#port-fcitx5-gtk).
- `-D EVENT_LOOP_BACKEND=libuv` — `auto` prefers libsystemd.

## Notes

- `build.sh` unpacks the source, because kpkg does not unpack a `.tar.zst`.
- The English word list must lie packed in `src/modules/spell/`, or the build downloads it. Its name
  and hash are also in that directory's `CMakeLists.txt`: change both together.
