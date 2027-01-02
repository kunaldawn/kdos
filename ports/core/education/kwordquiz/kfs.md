## About
KDE's flashcard trainer: cards, multiple choice or typed answers, with an editor for the decks.

## Notes
- `build.sh` installs `kdos-kvtml.xml`, because no other package defines `application/x-kvtml`, the
  type of a deck. Without it a deck does not open from the file manager.
- `build.sh` writes the menu entry. Its icon is `kwordquiz`, the name of the PNG files; upstream's
  names an SVG the panel does not read.
