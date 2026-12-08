## About

The m17n database is the data [m17n-lib](#port-m17n-lib) runs on. It holds:

- about 250 input methods (`.mim` files) for the Indic scripts, Sinhala, Thai, Vietnamese,
  Arabic, Cyrillic and many more;
- the font layout tables (`.flt`);
- character properties from the Unicode data;
- charset maps.

Its input methods are what [fcitx5-m17n](#port-fcitx5-m17n) offers to fcitx5, the program that
lets you type text your keyboard has no keys for. They appear by the names
`m17n_<language>_<method>`: `m17n_hi_inscript`, `m17n_ta_tamil99` and the rest. The database is
installed under `/usr/share/m17n`.

## Flags

- `--with-charmaps` — Says where the charset definitions are. From them the build makes the
  `.map` tables for ISO 8859, the IBM and Windows code pages and the CJK encodings. The build
  cannot complete without them. Upstream takes them from `localedata/charmaps` in glibc, the
  GNU C library. KDOS's C library is musl, and a musl system does not have that directory, so
  the recipe's second source is glibc's release tarball. Only the text charmaps are read from
  it; nothing of glibc is compiled or installed.

## Notes

`_glibc` names the glibc release the charmaps come from. A newer glibc changes no input method.
It can change a `.map` table where glibc corrected a charset, so a bump of `_glibc` is a bump of
this port's data.
