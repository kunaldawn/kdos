## About

zita-convolver is Fons Adriaensen's partitioned convolution engine: it applies a long impulse
response, a room or a loudspeaker correction, to audio in real time on top of
[fftw](#port-fftw)'s single-precision transforms. [easyeffects](#port-easyeffects) links it for
its Convolver effect.

## Notes

Upstream's `source/Makefile` appends `-march=native` to `CXXFLAGS`, which would build for the CPU
of the machine that compiles the package and crash with an illegal instruction on an older one.
The recipe passes `CXXFLAGS` on the `make` command line, which replaces every assignment the
Makefile makes, and keeps upstream's other switches (`-ffast-math -funroll-loops`) in it.

The recipe installs the header and the library itself instead of running `make install`: that
target runs `ldconfig`, which musl does not have, and creates only the `.so` link, not the
`libzita-convolver.so.4` link that the soname names and the dynamic linker looks for.
