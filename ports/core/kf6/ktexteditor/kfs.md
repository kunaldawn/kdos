## About

KTextEditor is KDE's text editor component: the part of a program that shows a text file and lets
you edit it. It is the editing part of [kate](#port-kate) and [kdevelop](#port-kdevelop). It
provides:

- syntax highlighting, through [syntax-highlighting](#port-syntax-highlighting);
- code folding and multiple cursors;
- the vi input mode;
- spell checking, through [sonnet](#port-sonnet);
- search and replace, and printing;
- a JavaScript scripting interface over Qt Qml.

It is both a library and a [kparts](#port-kparts) part, so [rkward](#port-rkward),
[cantor](#port-cantor) and other programs embed the same editor.

## Flags

- `-D ENABLE_KAUTH=ON` — Let the editor save a file the user may not write, through
  [kauth](#port-kauth). The editor asks polkit, the service that decides who may do an
  administrative task, for the right, and a helper writes the file as root. It is upstream's
  default on Linux; when it is on, the configure step requires KF6Auth.
- `-D CMAKE_DISABLE_FIND_PACKAGE_EditorConfig=ON` — Never look for the EditorConfig C library.
  With it the editor would apply a project's `.editorconfig` settings (indentation, line endings)
  to the files it opens. The library is not a port, so the switch keeps the result from depending
  on what is installed in the build root.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages translated into one language, and `ki18n_install()` would compile
  each one into a `.mo` file. KDOS passes the switch because the strings in the source are
  English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The configure step requires Qt Text to Speech, which the editor uses for reading the selection
aloud. That is why [qt6-qtspeech](#port-qt6-qtspeech) is in `depends`.
[qt6-qtdeclarative](#port-qt6-qtdeclarative) is there with it for the scripting interface.
