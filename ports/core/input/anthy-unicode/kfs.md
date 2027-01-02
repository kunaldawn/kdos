## About

The kana to kanji conversion under [fcitx5-anthy](#port-fcitx5-anthy), KDOS's Japanese input. It is
the maintained fork of Anthy.

## Flags

- `EMACS=no` — Look for no Emacs; one on the build machine would change the package.

## Notes

The source is the tag's archive, which has no `configure`, so `build.sh` runs `autogen.sh`. The
version in `anthy-unicode.pc` ends in the day of the build, not the day of the tag.
