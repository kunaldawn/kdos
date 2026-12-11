## About

This port is a set of table input methods for [fcitx5](#port-fcitx5), the program that lets you
type text your keyboard has no keys for. A table input method is a lookup table: you type a short
sequence of keys and the table says which character or word it stands for.

The tables KDOS builds cover:

- two Indic layouts, Malayalam phonetic and Tamil Remington;
- Amharic, Arabic, Cyrillic transliteration, Thai and Vietnamese VIQR;
- IPA through X-SAMPA, LaTeX and emoji.

The tables are run by the table engine of [fcitx5-chinese-addons](#port-fcitx5-chinese-addons),
which is built on [libime](#port-libime). The port is a member of the `lang-in` group
(`ports/groups`) with [fcitx5-sayura](#port-fcitx5-sayura); see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods).

## Flags

- `-D ENABLE_DEPRECATED=Off` — Leaves out the tables upstream lists as deprecated: its Bengali,
  Gujarati, Hindi, Kannada, Nepali, Punjabi and Telugu tables, and the Malayalam Inscript, Tamil
  Inscript and Tamil phonetic ones.

## Notes

The build compiles each `.txt` table into libime's binary `.main.dict` format with
`libime_tabledict`, a tool from [libime](#port-libime). The tables therefore follow libime's
dictionary format, and a libime release that changes it needs this port rebuilt.

The tables are data. The engine that types them is fcitx5-chinese-addons' `table` addon, which is
why that port is in `depends` and comes with the `lang-in` group.

kpkg, the KDOS package manager, does not unpack a `.tar.zst`, so `build.sh` unpacks the source
archive itself.
