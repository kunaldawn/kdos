## About

Piper is a neural text-to-speech engine. It runs a voice model from a file on the processor, through
[onnxruntime](#port-onnxruntime), so the text goes nowhere.

## Flags

- `-DPIPER_ESPEAKNG_ARCHIVE="$d/$_espeak_tar"` — the espeak-ng source to build, where upstream would clone it.

## Patches

- `espeak-ng-local-archive.patch` — builds espeak-ng from that archive with the tree's compiler flags, and passes dummy sonic paths, because espeak-ng otherwise clones sonic even with `USE_LIBSONIC` off.
- `pw-play-playback.patch` — speaks through PipeWire's `pw-play`; upstream calls `ffplay`, which the ffmpeg port does not build.

## Notes

- Piper calls `espeak_TextToPhonemesWithTerminator`, which no espeak-ng release has. On a bump, set
  `_espeak` to the commit in the new `CMakeLists.txt`, or a later one.
- Upstream builds with `skbuild`, which is not a port. `build.sh` does its steps by hand: compare
  them with upstream's `setup.py` on a bump.
- Mandarin voices download a model into the current directory the first time.
