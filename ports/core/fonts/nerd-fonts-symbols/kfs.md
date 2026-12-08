## About
Symbols Nerd Font is a font that holds only icons. A "Nerd Font" is an ordinary font patched to
add icon code points: file-type icons, version-control and powerline glyphs, and the rest. Symbols
Nerd Font carries those same icons as a face of its own, so they can be drawn as a fallback behind
any font instead of from a patched copy of it. Prompt themes, file managers' type columns and
status bars use them.

The port installs both upstream faces: `Symbols Nerd Font`, whose icons may be two cells wide, and
`Symbols Nerd Font Mono`, whose icons fit one cell.

## Notes
The release tarball is flat, with the fonts at its top level. kpkg unpacks a source with
`--strip-components=1`, which removes the first directory level of every path, and that leaves
`$SRC` without the fonts. So `build.sh` unpacks the tarball again itself.

Upstream's `10-nerd-font-symbols.conf` is not installed. It puts the proportional face first in
`monospace`, and a terminal then draws a double-width icon in a single cell.

The recipe writes its own `66-nerd-font-symbols.conf` instead. It `<accept>`s the Mono face behind
`monospace`, `Terminus` and `Terminus (TTF)`, and the proportional face behind `sans-serif` and
`serif`, so a symbol face is used only for code points the requested face lacks. The two Terminus
names are listed one by one, because a request for a concrete family carries no generic family for
the `monospace` rule to match.
