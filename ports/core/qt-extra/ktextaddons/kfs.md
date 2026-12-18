## About

KTextAddons is the set of text-editing add-ons that KDE PIM (KDE's mail, calendar and contacts
programs) and other KDE applications share. It provides:

- a translator with network engines (Google, Bing, DeepL, LibreTranslate, Lingva, Yandex),
- grammar checking through LanguageTool or Grammalecte,
- autocorrection,
- an emoji and emoticon picker,
- text-to-speech and speech-to-text (Google's service or a local Whisper model) for text
  fields,
- a custom rich-text editor,
- TextAutoGenerateText, a chat client for large language models.

KMail, the sieve editor and the rest of the KDE PIM stack link it, so the port is built before
that stack.

## Flags

- `-D BUILD_KIO_SUPPORT=ON` — Links [kio](#port-kio) for the add-ons that open or save files
  through KIO. On is upstream's default. The recipe names it so that the KIO-backed parts
  cannot drop out of the package unnoticed.
- `-D BUILD_DESIGNERPLUGIN=OFF` — Builds no Qt Designer plugin for the widgets. Upstream builds
  one by default, and the configure step then requires Qt's `UiPlugin` module from
  [qt6-qttools](#port-qt6-qttools), which this port's `depends` does not name.
- `-D ENABLE_WARN_OUTDATED=OFF` — Compiles out the banner that tells the user their version is
  more than six months old and asks them to upgrade. The banner measures age from the compile
  date, while KDOS updates the whole system as one release. It would appear on a current system
  half a year after its packages were built.
- `-D USE_FASTER_LINKER=OFF` — Links with the toolchain's own linker. Upstream's default looks
  for `wild` and then `mold` and switches to the first one installed, so the linker would
  depend on what happened to be present in the build root.
- `-D BERGAMOT_TRANSLATOR_PLUGIN=OFF` — Builds no offline Bergamot translator. It needs `slimt`,
  which is not a port, and upstream builds it only from a source checkout downloaded
  separately. Off is upstream's default; the recipe names it.
- `-D SPEAK_TO_TEXT_VOSK_PLUGIN=OFF` — Builds no Vosk speech recogniser. It needs the Vosk
  library, which is not a port; upstream points the builder at Vosk's prebuilt release
  archives. Off is upstream's default; the recipe names it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6TextToSpeech=ON` — Makes Qt Text-to-Speech from
  [qt6-qtspeech](#port-qt6-qtspeech) a requirement, so the configure step stops without it.
  Upstream looks for it as optional and builds `KF6TextEditTextToSpeech`, the read-aloud add-on
  for text fields, only when it is found.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

TextAutoGenerateText has no switch in this release. The library and its back-end plugins
(Ollama, Ollama Cloud, LM Studio, llama.cpp and a generic network endpoint) are built every
time. They do nothing until an application exposes them, and the PIM consumers are built with
that client off (`OPTION_ADD_AUTOGENERATETEXT=OFF` in libksieve, KMail and the sieve editor).

The network translators, LanguageTool and Google's speech-to-text send text to a remote service
only when the user selects one and configures it.

The configure step requires both of these libraries:

- Qt Keychain from [qtkeychain](#port-qtkeychain) keeps DeepL's and the language-model plugins'
  API keys in the secret store.
- Qt Multimedia from [qt6-qtmultimedia](#port-qt6-qtmultimedia) records the audio for
  speech-to-text.

Two engines are built every time and install their Python helpers in `/usr/bin`. Neither has a
switch.

- Kokoro is a Qt Text-to-Speech engine plugin (`texttospeech/KokoroTextToSpeechPlugin.so`)
  driven by `kokoro_helper.py`.
- Whisper speech-to-text is driven by `whisper_helper.py`.

Each engine runs its helper with the Python of a virtual environment in the user's home. The
add-on offers to create that environment and fill it with `pip` from the network (PyTorch and
`kokoro`, or `faster-whisper`). The models are downloaded from Hugging Face into
`~/.cache/huggingface` on first use. Until the user does that, the engine reports itself
unavailable; the package carries no Python dependency for them.

`KF6TextUtils` renders Markdown with a copy of cmark that the release carries in
`textutils/cmark-rc/` and installs as `libtextutils-cmark-rc-copy.so`. There is no switch to
use [cmark](#port-cmark) instead, so a security fix in cmark reaches this copy only through a
KTextAddons release.
