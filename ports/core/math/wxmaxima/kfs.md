## About

wxMaxima is the window of [maxima](#port-maxima): a worksheet of input cells with typeset results,
plots and text, over [wxwidgets](#port-wxwidgets).

## Flags

- `-D WXM_EMBED_HELP=ON` — Puts the manual inside the program. As files it would be HTML under
  `/usr/share/doc`, which the packager removes (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D WXM_EMBED_TRANSLATIONS=OFF` — Leaves the interface translations out of the program, where
  the packager's language rule would not reach them.
- `-D PANDOC=PANDOC-NOTFOUND` — Uses the HTML manual committed in the source. With pandoc
  found, the build converts it again.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON` — No target for the source code's documentation.
- `-D WXM_DISABLE_WEBVIEW=OFF` — with `-D WXM_DISABLE_QA=OFF`: keeps the help pane, a
  [webkitgtk](#port-webkitgtk) view, and the crash report dialog. Each is dropped with only a
  warning when wxWidgets was built without it.
- `-D WXM_USE_AI_TOOLS=OFF` — The tool server for AI assistants needs a newer wxWidgets than the
  port.
- `-D WXM_USE_FRIBIDI=ON` — Right-to-left text through [fribidi](#port-fribidi).
- `-D WXM_INTERPROCEDURAL_OPTIMIZATION=OFF` — No link-time optimisation, which the tree keeps for
  a short list of [hot libraries](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).
- `-D WXM_UNIT_TESTS=OFF` — with `-D WXM_ENABLE_PRECOMPILED_HEADERS=OFF`: no test programs, and no
  precompiled headers.
