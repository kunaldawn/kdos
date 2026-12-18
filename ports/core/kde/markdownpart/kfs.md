## About

markdownpart shows Markdown documents as formatted text. It is a KParts component, a piece of
user interface that a KDE program can embed inside its own window.

Kate's Markdown preview plugin and Konqueror embed it to show a `text/markdown` file as formatted
text, and follow links between documents inside it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg, the
  KDOS package manager, keeps English only and would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings that CMake prints for the project's own developers.

## Notes

The rendering is done by Qt itself. The part hands the text to `QTextDocument::setMarkdown()`,
which parses it with the md4c copy bundled in [qt6-qtbase](#port-qt6-qtbase). So no Markdown
library is a dependency, and the part follows whatever Markdown dialect that Qt release
implements.
