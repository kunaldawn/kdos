## About

pango lays out text: it splits a paragraph by script and font, shapes it with
[harfbuzz](#port-harfbuzz), breaks the lines and draws them through cairo. GTK 3 and 4 use it for
all their text.

## Flags

- `-Dxft=enabled` — build `pangoxft`; FLTK's configure stops without it.
- `-Dlibthai=enabled` — find word boundaries in Thai, which is written without spaces.
- `-Dbuild-testsuite=false`, `-Dbuild-examples=false` — both are built by default.

## Notes

- FreeType stays optional even with `-Dfreetype=enabled`. When it is missing, `pangoft2` and
  `pangoxft` are dropped silently.
- GTK's introspection data includes Pango's, so keep `-Dintrospection=enabled`.
