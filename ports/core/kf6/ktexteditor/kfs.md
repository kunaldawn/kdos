## About

KTextEditor is the editor inside [kate](#port-kate), [kdevelop](#port-kdevelop),
[rkward](#port-rkward) and [cantor](#port-cantor): highlighting, folding, a vi mode, spell checking
and scripting.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_EditorConfig=ON` — Does not read `.editorconfig`, because the
  library is not a port.

## Notes

The configure requires [qt6-qtspeech](#port-qt6-qtspeech), for reading a selection aloud.
