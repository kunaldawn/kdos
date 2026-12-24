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

The port builds upstream's master branch at a commit, the `_commit` helper, and not a release.
It is an exception to the rule that a port builds a released version, for one reason:
CVE-2026-41445. In `kiss_fftndr_alloc()`, the set-up of the multi-dimensional real transform, the
buffer size was multiplied in a 32-bit `int`, so large dimensions wrapped it and the transform
wrote past a buffer too small for it. Upstream fixed it on master after 131.2.0 and has tagged no
release since. The first fix's size check also refused valid sizes, which a later merge on the
branch (pull request #146) corrects, so the commit is master's head after that merge rather than
the earlier snapshot Alpine took. The library's version, soname (`libkissfft-float.so.131`) and
interface are 131's. The version, `131.2.0.git20261118`, is the last release and the commit's
date, which sorts after Alpine's `131.2.0_git20260422` row for the CVE, so
[`kdos cve`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-cve) reads it as fixed. The
version checker reports the port current while the commit is master's tip and unknown once master
moves on (see
[How the checker decides](../../../../docs/kdos/05-developer/writing-ports.md#how-the-checker-decides)).
It cannot offer a release tagged after the commit, because a URL naming a commit has no version to
put a tag's into, so the move back to a release, once upstream tags one, is made by hand.
