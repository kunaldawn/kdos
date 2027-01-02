## About

aview shows a picture in the terminal as ASCII art, through [aalib](#port-aalib), and `aaflip` plays
FLI animations. aview reads PNM only; `asciiview` converts any other format first.

## Flags

- `-Wno-implicit-int` — With the five beside it, allows old C that GCC 14 and later refuse.

## Patches

- `imagemagick7.patch` — Makes `asciiview` try `magick` first, which `depends` guarantees; upstream tries netpbm and `convert`.

## Notes

The `-Wno-` switches must reach `configure`, not only the compile. Its autoconf 2.13 test program is
old C too, and configure stops with
[C compiler cannot create executables](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-compiler-cannot-create-executables).
