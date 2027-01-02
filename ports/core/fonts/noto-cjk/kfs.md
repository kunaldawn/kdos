## About

Noto Sans CJK covers Chinese, Japanese and Korean. It is the fallback for any such character that a
program's own font lacks, ahead of [font-droid-fallback](#port-font-droid-fallback).

## Notes

- kpkg does not unpack a `.zip`; `build.sh` does.
- `70-noto-cjk.conf` picks the variant by the language of the text, so that the same character gets its
  Japanese, Korean or Chinese shape. `serif` gets the sans face, because no serif CJK face is
  installed.
- [noto-fonts-extra](#port-noto-fonts-extra) must not ship this file too: two packages cannot own one
  path.
