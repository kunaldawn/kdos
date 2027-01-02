## About
Droid Sans Fallback is the base image's only face with Chinese, Japanese and Korean, in 3.4 MB. Without
it that text shows as boxes. [noto-cjk](#port-noto-cjk) has the weights and the regional forms, and is
too large for the image.

## Notes
Keep this version and this file. `DroidSansFallbackFull.ttf`, and the file of the same name in later
Android releases, have no Korean.

The archive has no top directory. kpkg drops the first part of every path, so `build.sh` unpacks it
again.

Three rules hold in `67-droid-fallback.conf`, or this face is used in place of Noto:

- The number 67 sorts it after `65-nonlatin.conf` and the `noto-cjk-prefer-*` files.
- `serif` and `monospace` use `<match>`. An `<alias>` would mark a sans face as a serif one.
- The `scan` rule takes the languages off the face. With them it becomes the default for Japanese,
  Korean and Traditional Chinese users.
