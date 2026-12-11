## About

ghostwriter is KDE's editor for Markdown, a plain-text way of writing formatted documents. It gives
you a full-screen, distraction-free editing surface with focus and Hemingway modes, a live HTML
preview, a document outline, and word and reading-time statistics. It checks spelling through
[sonnet](#port-sonnet) and exports to HTML, PDF, ODT and DOCX.

The preview is a Qt WebEngine view, a web browser engine embedded in the window. It comes from
[qt6-qtwebengine](#port-qt6-qtwebengine), which upstream (the project that writes ghostwriter)
requires.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes [kdoctools](#port-kdoctools), which
  builds the handbook, a required package. Upstream looks for it as optional, so a missing one
  would leave the handbook out. With this flag a missing one stops the configure step instead.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The source carries three third-party trees under `3rdparty/`:

- cmark-gfm is GitHub's Markdown parser, written in C. It is compiled here as a static library
  and linked into the program. ghostwriter parses with it for the outline, the statistics and the
  built-in exporter.
- React and MathJax are built JavaScript that the preview loads. They are compiled into the
  program's resources as upstream ships them. They are the class of payload that
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)
  lets ship as released.

The other exporters are separate programs. ghostwriter looks for them on `PATH`, the list of
directories searched for commands, when the export dialog opens. They are `pandoc` from
[pandoc](#port-pandoc), which gives the PDF, ODT and DOCX formats, and `cmark` from
[cmark](#port-cmark). Both are in `depends` so that they are present at run time. MultiMarkdown is
not a port, so it never appears in the list.
