## About

KTextAddons is the set of text tools that KDE PIM shares: translation, grammar checks,
autocorrection, an emoji picker, speech and a rich-text editor. Build it before KMail and the rest
of PIM.

## Flags

- `-D ENABLE_WARN_OUTDATED=OFF` — Upstream shows an "outdated" banner six months after the compile
  date.
- `-D USE_FASTER_LINKER=OFF` — Upstream switches to `wild` or `mold` when it finds one.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6TextToSpeech=ON` — Requires [qt6-qtspeech](#port-qt6-qtspeech).
  The read-aloud part otherwise drops out in silence.

## Notes

The large-language-model client and its plugins have no switch and are always built. The PIM ports
turn them off on their side with `OPTION_ADD_AUTOGENERATETEXT=OFF`; keep that flag there.

The Kokoro voice and Whisper speech-to-text need PyTorch or `faster-whisper`. The program offers to
fetch them with pip into your home, and until then the engine says it is unavailable.

The Markdown code is a bundled copy of cmark with no switch for the [cmark](#port-cmark) port. A
security fix in cmark reaches it only with a new KTextAddons.
