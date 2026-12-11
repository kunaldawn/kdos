## About

KMouth speaks for people who cannot. You type a sentence, or pick one from a phrase book or the
history, and KMouth reads it aloud.

It is a KDE application on Qt 6 that speaks through Qt TextToSpeech
([qt6-qtspeech](#port-qt6-qtspeech)). This tree builds Qt TextToSpeech with its speech-dispatcher
engine only, so the voice comes from [speech-dispatcher](#port-speech-dispatcher) and its
[espeak-ng](#port-espeak-ng) module. Both are in `depends`, the recipe's list of ports that must
be installed first, because KMouth needs them at run time. The build does not look for them.

## Flags

- `-D BUILD_DOC=ON` — Builds the handbook and the `kmouth(1)` manual page through
  [kdoctools](#port-kdoctools), which is then a required package. The option is on by default
  upstream. Naming it means the handbook cannot drop out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Upstream sets `CMAKE_CXX_FLAGS_RELEASE` to `-Wall -Wno-switch -O2` itself, replacing CMake's
`-O3 -DNDEBUG`. A normal variable set in the project shadows the cache entry that the command
line would set, so a flag passed from `build.sh` could not change it. The port builds at
upstream's level.

The phrase books for Catalan, Dutch, German and Swedish are data the program reads, not message
catalogues, so they ship beside the English ones. The install also writes `/etc/xdg/kmouthrc`,
the toolbar layout upstream ships as the system default. It writes translated manual pages too,
and kpkg's language rule removes those.

The voice KMouth offers on its first start is Qt TextToSpeech's choice for the session's locale:
a voice whose language matches the locale's. Under the system's `en_US.UTF-8` that is an English
voice. Under `C.UTF-8` Qt's locale names no language. The voices that match it are then the
eSpeak NG voices whose language Qt cannot parse, so the first of those, Bishnupriya Manipuri,
would be picked. The choice is saved in `~/.config/kmouthrc`, and you change it in KMouth's
configuration.
