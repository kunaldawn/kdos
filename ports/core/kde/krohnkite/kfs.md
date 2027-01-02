## About

Kröhnkite is a tiling script for KWin with twelve layouts. It ships off. `kdos tiling on`,
`Meta+Shift+T`, the Welcome tour or the KWin Scripts page turn it on; see
[`kdos tiling`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-tiling).

## Notes

On a version bump, set `_rev` to the new tag's commit. The Makefile reads the version and the commit
from git, which a release archive does not have, so the recipe passes both.

The script copies its icons into the user's home when it loads. The port installs them in the system
theme too, under the same names, for the time before that copy.

Nothing checks the script's QML imports at build time. They come from [libplasma](#port-libplasma),
[plasma-workspace](#port-plasma-workspace) and [plasma5support](#port-plasma5support), and a missing
one shows only when KWin loads the script.
