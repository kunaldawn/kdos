## About
This port is a fontconfig default with no source of its own. Han characters are the characters
that Chinese, Japanese and Korean (CJK) share, and the same character can have a different glyph
form in each language.

The port makes [noto-cjk](#port-noto-cjk)'s Korean variant the first CJK face of `sans-serif`,
`serif` and `monospace`, so Han text the program has not tagged with a language is drawn with
Korean glyph forms. The `lang-ko` group installs it.

It is needed because a KDOS session runs with `LANG=en_US.UTF-8`. No CJK language reaches
fontconfig unless a document names one, and `70-noto-cjk.conf` only acts on a language.
Fontconfig's own `65-nonlatin.conf` already reaches the KR faces first for `sans-serif` and
`monospace`. Its `serif` list, though, names Noto Serif CJK KR, which is not installed, so `serif`
falls through to Noto Sans CJK JP. This port makes all three Korean rather than leaving them to
the order of those lists.

## Notes
The recipe writes `/etc/fonts/conf.d/64-noto-cjk-prefer-ko.conf`. The file holds one
`<alias><prefer>` per generic family (`Noto Sans CJK KR` for `sans-serif` and `serif`,
`Noto Sans Mono CJK KR` for `monospace`). A generic family is a name such as `sans-serif` that
stands for a kind of font rather than one particular font.

A `prefer` is inserted just before the generic name, after every face an earlier file preferred,
so the number in the file name decides where the face lands:

- At 64 the file comes after `56-noto-preferred.conf`, `57-dejavu-*.conf` and `60-latin.conf`,
  which keep Latin, Greek, Cyrillic and the other scripts on their own faces.
- It comes before fontconfig's `65-nonlatin.conf`, whose `sans-serif` and `monospace` lists name
  Noto Sans CJK KR. Running first, this file makes the Korean face the first CJK face of all three
  lists for text with no language, and it lands at the same place as its Japanese and Chinese
  counterparts.
- `70-noto-cjk.conf` still runs after it, so text that does carry a CJK language keeps that
  language's variant.

With two of the three installed, the lower file name comes first: `ja` before `ko` before `zh`.
