## About
wxMaxima is the window of [maxima](#port-maxima): a worksheet with typeset results, plots and text.

## Flags
- `-D WXM_EMBED_HELP=ON` — Puts the manual in the program; as files, the packager would
  [remove it](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).
- `-D WXM_EMBED_TRANSLATIONS=OFF` — The packager cannot remove translations from inside the program.
- `-D PANDOC=PANDOC-NOTFOUND` — Uses the HTML manual in the source. With pandoc it is converted again.
- `-D WXM_USE_AI_TOOLS=OFF` — It needs a newer [wxwidgets](#port-wxwidgets).

## Notes
wxMaxima drops its help pane or its crash window, with only a warning, when wxwidgets was built without
what they need.
