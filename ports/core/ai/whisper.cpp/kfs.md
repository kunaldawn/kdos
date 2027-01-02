## About

whisper.cpp turns speech into text on this machine, with OpenAI's Whisper models. `whisper-cli`
transcribes a file and `whisper-stream` the microphone. The English base model is the
[whisper-model-base-en](#port-whisper-model-base-en) port.

## Flags

- `-DWHISPER_SDL2=ON` — build `whisper-stream`, which reads the microphone through SDL.
- `-DWHISPER_COMMON_FFMPEG=ON` — also read Opus, AAC and a video's sound, through
  [ffmpeg](#port-ffmpeg).
- `-DWHISPER_USE_SYSTEM_GGML=ON` — link the [libggml](#port-libggml) port; the bundled copy would
  overwrite its files, and `build.sh` stops if it does.

## Patches

- `sdl2-stream-only.patch` — drops the other SDL examples; one of them, `talk-llama`, downloads llama.cpp at configure time.
