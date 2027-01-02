## About
KDE's Markdown editor, with a live preview in [qt6-qtwebengine](#port-qt6-qtwebengine).

## Notes
It runs [pandoc](#port-pandoc) and [cmark](#port-cmark) to export, and looks for them on `PATH` when
the export dialog opens. Only `depends` puts them there: without pandoc the dialog has no PDF, ODT or
DOCX.
