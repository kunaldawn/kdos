## About

[PyQt6-WebEngine]{.idx} lets Python show web pages with Qt WebEngine. Calibre, qutebrowser and Spyder use
it.

## Notes

Its version must be of the same line as [qt6-qtwebengine](#port-qt6-qtwebengine), and `series` holds it
there: move both together. Bindings of a later line name functions that the engine lacks, and do not
compile.
