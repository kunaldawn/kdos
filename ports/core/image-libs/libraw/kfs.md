## About

LibRaw decodes [camera raw files]{.idx}: CR3, NEF, ARW, DNG and the other formats a camera writes
before any processing. The JPEG a camera writes beside a raw file is a lossy preview it made
itself. LibRaw is what gets the picture out of the raw one.

darktable, rawtherapee, gthumb, imagemagick, libvips, openimageio, gegl and KDE's libkdcraw link
it.

## Flags

- `${CFLAGS/-O2/-O3}` — Compile at the optimisation level `-O3` instead of the tree's `-O2`.
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port) says when a recipe
  raises the level.
- `--disable-examples` — Build none of the sample programs (`dcraw_emu`, `raw-identify` and the
  others). The programs that use LibRaw link the library.
- `--enable-openmp` — Parallelise the demosaic algorithms and several decoders (Canon CR3,
  Fujifilm compressed, Panasonic) with OpenMP, a way for a C or C++ program to spread a loop over
  several processor cores. OpenMP runs over gcc's `libgomp`, and `gcc` is in `depends` for that
  library.
- `--enable-jpeg` — With `--enable-lcms` and `--enable-zlib`, decode lossy-compressed DNG files
  through libjpeg-turbo, apply colour profiles through lcms2, and read deflate-compressed DNG
  through zlib.

## Notes

The configure probe for OpenMP drops it without an error when the compiler refuses `-fopenmp`. A
build could then finish without the parallel code and nobody would see it. When the probe
succeeds, it adds `-fopenmp` to `libraw.pc`, so `build.sh` checks after the install that the flag
is there.

The source is the GitHub tag archive, which carries no generated configure script. `build.sh`
therefore runs `autoreconf -f -i` first to generate one, and `autoconf`, `automake` and `libtool`
are dependencies for that.
