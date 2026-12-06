## About

Table input methods for [fcitx5](#port-fcitx5), run by the table engine of
[fcitx5-chinese-addons](#port-fcitx5-chinese-addons) over [libime](#port-libime): Indic tables
(Bengali, Gujarati, Hindi, Kannada, Malayalam phonetic, Tamil Remington, Telugu and more),
Amharic, Arabic, Cyrillic transliteration, Thai, Vietnamese VIQR, IPA through X-SAMPA, LaTeX and
emoji. It is a member of the `lang-in` group (`ports/groups`) with
[fcitx5-sayura](#port-fcitx5-sayura); see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods).

## Flags

- `-D ENABLE_DEPRECATED=Off` — Leaves out the tables upstream keeps only for old configurations.

## Notes

The build compiles each `.txt` table into libime's binary `.main.dict` with `libime_tabledict`,
from [libime](#port-libime), so the tables follow libime's dictionary format and a libime release
that changes it needs this port rebuilt. The tables are data: the engine that types them is
fcitx5-chinese-addons' `table` addon, which is why that port is in `depends` and comes with the
`lang-in` group. kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive
itself.
