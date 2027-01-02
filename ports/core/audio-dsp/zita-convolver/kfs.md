## About

zita-convolver applies a long impulse response to audio in real time.
[easyeffects](#port-easyeffects) links it for its Convolver effect.

## Notes

- The makefile adds `-march=native`, and the library would crash on an older processor. `CXXFLAGS`
  on the `make` command line replaces it; keep it there.
- Do not use `make install`. It runs `ldconfig`, which musl does not have, and leaves out the
  `.so.4` link that programs load.
