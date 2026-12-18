## About
Noto Sans and Noto Sans Mono are two fonts. Noto Sans is proportional: each letter takes the width
it needs. Noto Sans Mono is fixed-width: every character is the same width.

Noto Sans is the system's default proportional face, and Noto Sans Mono is a fixed-width face
behind it. Programs find fonts through fontconfig, the library that keeps a list of installed
fonts and answers a request for a family. This recipe writes a preference file for it,
`56-noto-preferred.conf`. The file puts Noto Sans at the head of fontconfig's `sans-serif` list
and Noto Sans Mono into `monospace`, so a program that asks for a generic family gets Noto.

In `monospace`, the image's own `45-kdos-mono.conf` runs first and puts JetBrains Mono ahead of
Noto Sans Mono (see [ttf-jetbrains-mono](#port-ttf-jetbrains-mono)). Noto Sans Mono then draws the
Latin Extended, Greek and Cyrillic letters JetBrains Mono lacks.

Plasma's interface font, set in `kdeglobals`, is Noto Sans 10 by name (see
[Type](../../../../docs/kdos/03-architecture/design-language.md#type)).

These sources cover Latin, Greek and Cyrillic. [noto-fonts-extra](#port-noto-fonts-extra) and
[noto-cjk](#port-noto-cjk) add the other scripts.

## Notes
The port has two sources: upstream's release `.zip` files for Noto Sans and for Noto Sans Mono.
Upstream publishes the two separately and gives each its own version number, so the recipe pins the
Mono release in a helper of its own, `_mono`.

kpkg copies a `.zip` into `$SRC` without unpacking it, so `build.sh` unzips each one into a
directory of its own.

Each archive carries several builds of the face: hinted and unhinted TTF, OTF, and variable fonts.
A hinted font carries extra instructions that fit its outlines to the pixel grid at small sizes.
The recipe installs the hinted TTFs, in the weights its two `for` loops name.

fontconfig reads its configuration files in the order of their names. `56-noto-preferred.conf`
must sort before the `57-dejavu-*.conf` files, so that Noto comes ahead of DejaVu in each list.

Noto Sans Mono carries the box-drawing and block sets, but not the diagonal arrows, some dingbats
and a few other symbols. fontconfig finds those further down the list: in Terminus (TTF) where it
has them, otherwise in DejaVu.
