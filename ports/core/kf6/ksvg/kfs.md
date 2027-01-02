## About

KSvg draws the SVG artwork of a Plasma style in the colours of the current scheme.
[libplasma](#port-libplasma), the lock screen, [aurorae](#port-aurorae) and [kwin](#port-kwin) draw
through it. It carries no artwork.

## Notes

A port that ships a Plasma style must raise `Version` in its `metadata.json` with every change to
its images. KSvg caches the drawn images per user and looks only at that version and at file times,
and every packaged file has
[the same time](../../../../docs/kdos/03-architecture/packaging.md#reproducible-packages). Without
the change a user keeps seeing the old style.
