## About

SDL2_image loads image files for SDL 2 programs. It is built on [sdl2-compat](#port-sdl2-compat).

## Flags

- `-DSDL2IMAGE_STRICT=ON` — Stops when the library of a named format is missing, and does not drop
  the format in silence.
- `-DSDL2IMAGE_DEPS_SHARED=OFF` — Links each codec library, so the package solver sees it. Upstream
  opens them at run time.
- `-DSDL2IMAGE_BACKEND_STB=OFF` — Reads PNG and JPEG with the ports, not a bundled decoder.
- `-DSDL2IMAGE_JXL=ON` — Reads JPEG XL.
- `-DSDL2IMAGE_SAMPLES=OFF` — Builds no sample programs.
