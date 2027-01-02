## About
KDebugSettings chooses which diagnostic messages KDE programs print. It writes your choices to
`~/.config/QtProject/qtlogging.ini`, which each Qt program reads when it starts.

## Flags
- `-D USE_FASTER_LINKER=OFF` — Upstream otherwise links with `wild` or `mold` when one is installed.
