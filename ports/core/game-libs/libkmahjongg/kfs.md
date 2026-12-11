## About

libkmahjongg is a library for the KDE Mahjongg games. It holds their tile sets and backgrounds, the
code that loads and renders them, and the selectors where you pick a tile set and a background.
[kmahjongg](#port-kmahjongg) and [kshisen](#port-kshisen) draw their boards through it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_SVG_CHECKS=OFF` — Builds no SVG rendering checks. These compare each tile set's
  rendering with ImageMagick's `compare`. Off is already upstream's default; the recipe names it.
