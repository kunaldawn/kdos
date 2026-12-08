## About
noto-fonts-extra is a set of fonts for writing systems beyond the ones
[noto-fonts](#port-noto-fonts) covers. It holds the Noto Sans faces for these scripts: Arabic,
Hebrew, Armenian, Georgian, the Indic scripts, Sinhala, Thai, Lao, Khmer, Myanmar and Ethiopic.
Without them a script that no other installed face covers renders as empty boxes. Chinese,
Japanese and Korean are [noto-cjk](#port-noto-cjk)'s.

## Notes
Noto publishes each script from its own repository with its own version. The recipe's `version`
is therefore a meta-version: a number for the port as a whole, not for any one face. Each face is
pinned in a helper of its own (`_arab`, `_beng` and the rest), which its `source` and `sha256 =`
lines read.

`ports/update` looks at notofonts/arabic, whose newest tag can be a Noto Naskh Arabic release with
no Noto Sans Arabic asset, so it may offer an upgrade this port must not take. Bump the helpers by
hand instead.

`build.sh` unzips each archive into a directory named after its family. It then installs the
hinted TTFs of the weights its list names: Regular, Light, Medium, SemiBold and Bold. Oriya is the
exception, because its release has no Light, Medium or SemiBold.

`56-noto-scripts.conf` is the fontconfig rule file the recipe writes. It sorts between
`56-noto-preferred.conf` and the `57-dejavu-*.conf` files, so these faces come before DejaVu,
which also claims Arabic, Hebrew, Armenian, Georgian and Lao. A face is named in its lists only if
it carries no symbol or Latin coverage that would take the place of the default faces. For that
reason Gurmukhi and Sinhala are installed but not listed, and no CJK face is ever named there.
