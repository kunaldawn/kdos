## About

Waypipe shows a program that runs on another machine in a window here: `waypipe ssh host program`. The
other machine needs waypipe too.

## Flags

- `-Dbuild_c=false` — leaves out the older C version.
- `-Dwith_video=enabled` — the `--video` option, through [ffmpeg](#port-ffmpeg); [shaderc](#port-shaderc) compiles its shaders.
- `-Dwith_dmabuf=enabled`, `-Dwith_gbm=enabled` — windows drawn by the graphics card.
- `-Dwith_lz4=enabled`, `-Dwith_zstd=enabled` — compression.

## Notes

- Each `with_` option is `auto` upstream, which drops a feature without a word when its library, or
  [bindgen](#port-bindgen), is missing.
- bindgen reads the C headers with libclang, so [clang](#port-clang) is in `depends` and
  `LIBCLANG_PATH` is set.
- [openssh](#port-openssh) is in `depends` because `waypipe ssh` runs `ssh`.
