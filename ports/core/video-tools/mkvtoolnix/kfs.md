## About
[MKVToolNix]{.idx} makes, splits, edits and inspects Matroska (`.mkv`) and WebM files. `mkvmerge`,
`mkvextract`, `mkvinfo` and `mkvpropedit` are its commands, and `mkvtoolnix-gui` has a window.

## Flags
- `ac_cv_path_INKSCAPE=` — Hide Inkscape, which
  [crashes in the build](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-optional-tool-found-in-the-tree)
  while it draws Windows icons.
- `--disable-update-check` — No daily check for a new release.
- `--disable-precompiled-headers` — On by default.

## Notes
`drake` comes with the source and needs only [ruby](#port-ruby).

The desktop entry is the recipe's own, because upstream's has no `StartupWMClass`.
