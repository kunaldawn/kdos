## About
Noto Sans is the system's default proportional face, and Noto Sans Mono a fixed-width face behind
it. The preference file this recipe writes, `56-noto-preferred.conf`, puts Noto Sans at the head
of fontconfig's `sans-serif` and Noto Sans Mono into `monospace`, so a program that asks for a
generic family gets Noto. In `monospace`, the image's own `45-kdos-mono.conf` runs first and puts
JetBrains Mono ahead of it (see [ttf-jetbrains-mono](#port-ttf-jetbrains-mono)); Noto Sans Mono
then draws the Latin Extended, Greek and Cyrillic letters JetBrains Mono lacks. Plasma's interface
font, set in `kdeglobals`, is Noto Sans 10 by name (see
[Type](../../../../docs/kdos/03-architecture/design-language.md#type)).

These sources cover Latin, Greek and Cyrillic; [noto-fonts-extra](#port-noto-fonts-extra) and
[noto-cjk](#port-noto-cjk) add the other scripts.

## Notes
The two sources are upstream's release `.zip` files for Noto Sans and Noto Sans Mono, which are
published separately and versioned apart; the Mono release is pinned in the recipe's `_mono`
helper. kpkg copies a `.zip` into `$SRC` without unpacking it, so `build.sh` unzips each into a
directory of its own. Each archive carries several builds of the face (hinted and unhinted TTF,
OTF, variable fonts); the recipe installs the hinted TTFs, in the weights its two `for` loops name.

`56-noto-preferred.conf` must sort before the `57-dejavu-*.conf` files, so that Noto comes ahead
of DejaVu in each list. Noto Sans Mono carries the box-drawing and block sets but not the diagonal
arrows, some dingbats and a few other symbols, and fontconfig finds those further down the list:
in Terminus (TTF) where it has them, otherwise in DejaVu.
