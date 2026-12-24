## About

KTextWidgets supplies rich text editing widgets for KDE programs. A widget is a ready-made piece
of a window, here a text box you can type formatted text into. The library provides `KTextEdit`
and `KRichTextEdit` with spell checking through [sonnet](#port-sonnet), the find and replace
dialogs, and reading the text aloud. Many KDE applications link it.

## Flags

- `-D WITH_TEXT_TO_SPEECH=ON` — Build the "Speak Text" action of `KTextEdit`, which works through
  Qt's TextToSpeech module. It is upstream's default; when it is on, the configure step requires
  [qt6-qtspeech](#port-qt6-qtspeech), which is why that port is in `depends`.
- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no Qt Designer plugin for the widgets, which upstream
  builds by default. Qt Designer is Qt's program for laying out windows by drawing them.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the library's messages translated into one language, and `ki18n_install()` would compile
  each one into a `.mo` file. KDOS passes the switch because the strings in the source are
  English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
