## About

The m17n database is the data [m17n-lib](#port-m17n-lib) runs on: about 250 input methods (`.mim`
files) for the Indic scripts, Sinhala, Thai, Vietnamese, Arabic, Cyrillic and many more, the font
layout tables (`.flt`), character properties from the Unicode data, and charset maps. Its input
methods are what [fcitx5-m17n](#port-fcitx5-m17n) offers to fcitx5, by the names
`m17n_<language>_<method>`: `m17n_hi_inscript`, `m17n_ta_tamil99` and the rest. The database is
installed under `/usr/share/m17n`.

## Flags

- `--with-charmaps` — Where the charset definitions are, from which the build makes the `.map`
  tables for ISO 8859, the IBM and Windows code pages and the CJK encodings. The build cannot
  complete without them, and upstream takes them from glibc's `localedata/charmaps`, which a musl
  system does not have, so the recipe's second source is glibc's release tarball. Only the text
  charmaps are read from it; nothing of glibc is compiled or installed.

## Notes

`_glibc` names the glibc release the charmaps come from. A newer glibc changes no input method;
it can change a `.map` table where glibc corrected a charset, so a bump of `_glibc` is a bump of
this port's data.
