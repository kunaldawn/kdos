## About
A dictionary program for StarDict, DSL, MDict, Babylon and ZIM files. No port installs dictionary
data; see
[GoldenDict-ng ships with no dictionary](../../../../docs/kdos/06-reference/known-gaps.md#goldendict-ng-ships-with-no-dictionary).

## Flags
- `-Wl,-z,stack-size=8388608` — musl gives a thread 128 KiB unless the program asks for more. The
  thread that loads dictionaries needs more, and the program crashes at start without this.
- `-D WITH_EPWING_SUPPORT=OFF` — EPWING needs libeb, which is not a port.
- `-D WITH_FFMPEG_PLAYER=OFF` — Qt Multimedia plays the sounds.
- `-D WITH_TTS=ON` — Speak words with [qt6-qtspeech](#port-qt6-qtspeech); off by default.

## Patches
- `offline-defaults.patch` — Turns off three first-run defaults that use the network: the release check, the dict.org server and the English Wikipedia and Wiktionary.

## Notes
- The program adds `/usr/share/stardict/dic` as a source at its first start.
  [sdcv](#port-sdcv) creates that directory.
- `build.sh` writes the menu entry. `StartupWMClass` must stay
  `io.github.xiaoyifang.goldendict_ng`, the window's app_id.
