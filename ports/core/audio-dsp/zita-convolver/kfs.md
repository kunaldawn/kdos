## About

zita-convolver is Fons Adriaensen's partitioned convolution engine. It applies a long impulse
response, a room or a loudspeaker correction, to audio in real time on top of
[fftw](#port-fftw)'s single-precision transforms. An impulse response records how a system
changes a single click, and convolution applies that same change to any audio.
[easyeffects](#port-easyeffects) links it for its Convolver effect.

## Notes

Upstream's `source/Makefile` appends `-march=native` to `CXXFLAGS`. That flag would build for the
CPU of the machine that compiles the package, and the library would crash with an illegal
instruction on an older one. The recipe passes `CXXFLAGS` on the `make` command line, which
replaces every assignment the Makefile makes, and keeps upstream's other switches
(`-ffast-math -funroll-loops`) in it.

The recipe installs the header and the library itself instead of running `make install`, for two
reasons. That target runs `ldconfig`, which musl, the C library KDOS is built on, does not have.
It also creates only the `.so` link, not the `libzita-convolver.so.4` link that the soname names
and the dynamic linker looks for. The soname is the name recorded inside a shared library, and
the dynamic linker loads shared libraries when a program starts.
