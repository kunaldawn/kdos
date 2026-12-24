## About

JetBrains Mono is a monospace font: every character has the same width, which keeps code and
terminal output lined up. It has a tall x-height (the height of a lowercase x), a slashed or dotted
0, an open 1 and a distinct l and I.

In KDOS it is the desktop's monospace face. Plasma uses it as its fixed-width font, and so it is
the font of Konsole, Kate's editor and the clocks on the login and lock screens.

The port installs the static hinted TrueType files of both families:

- `JetBrains Mono`, which has programming ligatures, single glyphs that replace a sequence of
  characters;
- `JetBrains Mono NL`, the same design without them.

The Plasma splash screen is the exception. It draws in Terminus (TTF), from
[terminus-ttf](#port-terminus-ttf), when that face is installed, and falls back to JetBrains Mono
without it.

## Notes

The release is a zip. `kpkg` copies a zip into the source directory whole rather than unpacking
it, so `build.sh` unpacks it from the port directory with [unzip](#port-unzip).

The zip holds more than the port installs. The static faces in `fonts/ttf/` are installed, one
file for each weight and style. The variable fonts in `fonts/variable/`, where one file covers a
range of weights, and the web fonts are not. The static files are the ones to install because:

- A variable face beside the static ones registers the same family twice with fontconfig, the
  library programs use to find fonts. Which file a program then gets for a weight depends on
  fontconfig's match order.
- The static files carry TrueType hinting for every weight. Hinting is the set of instructions
  that fits a glyph's outline to the pixel grid, and it is what a 10 pt face at 1 and 1.25 scale
  needs.

The faces are installed as upstream built them, and are not compiled here. That puts them under
the compiled font data class of
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
Upstream compiles them from the Glyphs sources in its repository with `gftools builder` and
`fontmake`, a Python toolchain that is not ported, and the release zip holds only the built faces.

The port ships no fontconfig rule. Making JetBrains Mono the first `monospace` family is the
desktop's choice. The image makes it in `/etc/fonts/conf.d/45-kdos-mono.conf`, and Plasma's
`fixed` font key names the font as well (see
[Type](../../../../docs/kdos/03-architecture/design-language.md#type)).

`OFL.txt` sits at the top of the zip rather than of the source directory, so `build.sh` installs
it as the licence.
