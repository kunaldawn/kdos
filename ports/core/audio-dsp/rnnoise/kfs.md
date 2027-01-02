## About

RNNoise is Xiph's [noise suppression]{.idx} for speech: a small neural network that removes
background noise from a 48 kHz voice signal. [obs-studio](#port-obs-studio), [mlt](#port-mlt),
[sdrangel](#port-sdrangel) and [easyeffects](#port-easyeffects) link it.

## Flags

- `--enable-x86-rtcd` — build the SSE4.1 and AVX2 code too and choose at run time; passed on x86_64
  only.

## Notes

- Use the release tarball. It has the trained weights in `src/rnnoise_data.c`; a git checkout has
  none, and its `autogen.sh` downloads them.
- Without the patch, the AVX2 code that `--enable-x86-rtcd` turns on does not compile.
- [freedv-gui](#port-freedv-gui) builds its own copy of RNNoise with its own weights, not this port.
