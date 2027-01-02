## About
`kdos-addons` is what KDOS offers in place of KDE's online store: wallpapers, colour schemes, two KWin
scripts and two widgets. Nothing in it is on until you pick it. See
[Add-ons](../../../docs/kdos/04-programs/plasma-shell.md#add-ons).

## Notes
**The wallpapers and the schemes are generated, and never committed.** `genaddons.py` takes the
colours from `palettes.txt` and from `src/libs/libkcolor/kcolor.h`.

**A colour that cannot be read fails the build.** Text must reach a contrast of 4.5:1, also on the
selection, and a decoration 3:1. The script first moves a palette's colour toward the text colour. To
see what it moved:

```sh
python3 src/art/kdos-addons/genaddons.py --kcolor src/libs/libkcolor/kcolor.h \
    --palettes src/art/kdos-addons/palettes.txt --report
```

**Name no add-on `KDOS…`.** `kdos theme` takes such a name for one of its accents, and replaces it when
the accent changes.

**Draw the wallpapers with shapes and gradients only.** QtSvg draws no filter, pattern or clip path.

**The login screen's winter pictures are made here as PNG**, and dimmed by `kdos-theme` so that the
login's text can be read.

**A new palette needs its copyright line in `LICENSE.notice`.**
