## About

SDL2_ttf draws text for SDL 2 programs, with [freetype2](#port-freetype2). It is built on
[sdl2-compat](#port-sdl2-compat).

## Flags

- `-DSDL2TTF_HARFBUZZ=ON` — Shapes text with [harfbuzz](#port-harfbuzz). Without it ligatures,
  combining marks and right-to-left scripts come out wrong.
- `-DSDL2TTF_SAMPLES=OFF` — Builds no sample programs.
