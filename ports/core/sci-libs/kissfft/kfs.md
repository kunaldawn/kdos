## About

KISS FFT is a small fast Fourier transform library in C: complex and real transforms of any length
whose factors are 2, 3, 4 and 5 (others work, more slowly), in one or more dimensions. KDE's
[dragon-media-backend](#port-dragon-media-backend) computes its spectrum data with it, for the
visualisations of the players built on it.

## Flags

- `-D KISSFFT_DATATYPE=float` — Build the single-precision library, `libkissfft-float.so`, with
  its `kissfft-float.pc`, which is the one dragon-media-backend asks pkg-config for. Float is
  upstream's default; the recipe names it, because the datatype is part of the library's and the
  pkg-config file's names.
- `-D KISSFFT_STATIC=OFF` — A shared library, upstream's default, named.
- `-D KISSFFT_PKGCONFIG=ON` — Install the pkg-config file, upstream's default, named.
- `-D KISSFFT_OPENMP=OFF` — No OpenMP build. Off is upstream's default; on, the library and its
  pkg-config file take an `-openmp` suffix that no consumer looks for.
- `-D KISSFFT_TEST=OFF` — With `-D KISSFFT_TOOLS=OFF`: no test programs and no command-line tools
  (`fastconv`, `fft`, `psdpng` and the rest), both built by default upstream. The tests need
  FFTW and Python with NumPy, `psdpng` needs libpng, and nothing in the tree uses either.

## Notes

The CMake package it installs is `kissfft`, with a `float` component, under
`/usr/lib/cmake/kissfft`; dragon-media-backend tries pkg-config first and finds it there.
