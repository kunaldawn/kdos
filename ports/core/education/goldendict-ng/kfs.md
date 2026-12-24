## About

GoldenDict-ng is a dictionary program. It looks words up in local dictionary files: StarDict,
DSL, MDict, Babylon, ZIM and others. It uses [hunspell](#port-hunspell) morphology to find a
word's base form. It can also pronounce words through Qt's speech and multimedia modules, and pop
up a translation for selected text. The program is called `goldendict`.

## Flags

- `-Wl,-z,stack-size=8388608`, added to `LDFLAGS` — Asks for an 8 MiB stack in the program's
  `PT_GNU_STACK` header. The stack is the memory a thread uses for the local data of the
  functions it is running. 8 MiB is the size a thread gets by default on glibc, the C library
  upstream develops on. musl, the C library here, gives each new thread 128 KiB unless that
  header asks for more. The pooled thread that loads dictionaries overruns 128 KiB in
  `Dsl::makeDictionaries`, whose DSL scanner alone keeps a 64 KiB read buffer on the stack, and
  the program crashes at start, before its window.
- `-D CMAKE_SKIP_INSTALL_RPATH=ON` — Installs the program with no `RPATH`, a library search path
  stored in the program file. It needs none, because every library it loads is in `/usr/lib`.
- `-D WITH_EPWING_SUPPORT=OFF` — Leaves out EPWING dictionaries. They need libeb, which is not a
  port, and upstream turns the option on by default and then requires the library.
- `-D WITH_FFMPEG_PLAYER=OFF` — Leaves out the FFmpeg audio player. Upstream's own description
  calls it useless on Qt 6.8 and later, where Qt Multimedia does the same job.
- `-D WITH_QT_MULTIMEDIA=ON` — Plays pronunciations through [qt6-qtmultimedia](#port-qt6-qtmultimedia).
  It is upstream's default.
- `-D WITH_ZIM=ON` — Reads ZIM archives, such as offline Wikipedia, through [libzim](#port-libzim).
  It is upstream's default.
- `-D WITH_TTS=ON` — Speaks words with [qt6-qtspeech](#port-qt6-qtspeech)'s text to speech. It is
  off by default upstream.
- `-D WITH_X11=ON` — Builds the X11 half of the program: global hotkeys and the selection popup
  through libX11 and libXtst. These work for X11 windows under Xwayland. It is upstream's
  default, and upstream marks turning it off, which gives a pure Wayland build, as experimental.
- `-D USE_ALTERNATIVE_NAME=OFF` — Keeps the program name `goldendict` and the data directory
  `/usr/share/goldendict`, rather than `goldendict-ng`. It is upstream's default.

## Patches

- `offline-defaults.patch` — Changes three first-run defaults in `src/config.cc`, each of which reaches the network: `checkForNewReleases` goes from true to false, the preset dict.org server from enabled to disabled, and the preset English Wikipedia and English Wiktionary sources (`makeDefaultMediaWikis`) from enabled to disabled. Each stays one checkbox away in Preferences and in the Dictionaries dialog.

## Notes

No port installs dictionary data, and with the online sources off a new profile has nothing to
look a word up in. On its first start the program adds `/usr/share/stardict/dic`, a directory
that [sdcv](#port-sdcv) creates, as a recursive source. Dictionary files copied there are found
at the next rescan (see
[GoldenDict-ng ships with no dictionary](../../../../docs/kdos/06-reference/known-gaps.md#goldendict-ng-ships-with-no-dictionary)).

`build.sh` removes `/usr/share/goldendict/locale`, the translations. English is the program's
untranslated source text, so it needs no file there.

Upstream's menu entry is replaced with one the recipe writes. `setDesktopFileName` makes the
Wayland app_id `io.github.xiaoyifang.goldendict_ng`. The app_id is the name a window announces,
and the entry gives the same name as `StartupWMClass` so that the desktop can match the window to
the entry.
