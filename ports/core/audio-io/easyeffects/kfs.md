## About

Easy Effects puts audio effects on PipeWire streams: an equaliser, compressor, limiter, noise
reduction, a convolver and about thirty more, on every application's output or on the
microphone, with presets per output device. Version 8 is a Qt 6 and KDE Frameworks program
with a Kirigami interface. Most effects are [lsp-plugins](#port-lsp-plugins) LV2 plug-ins loaded
through [lilv](#port-lilv); the rest are built in, from [rnnoise](#port-rnnoise),
[webrtc-audio-processing](#port-webrtc-audio-processing), [soundtouch](#port-soundtouch),
[libbs2b](#port-libbs2b), [libmysofa](#port-libmysofa), [libebur128](#port-libebur128) and
[zita-convolver](#port-zita-convolver).

## Flags

- `-D ENABLE_RNNOISE=ON` — the RNNoise noise-reduction effect. Upstream's default; named so a
  missing [rnnoise](#port-rnnoise) is a link failure rather than an effect quietly absent.
- `-D ENABLE_LIBPORTAL=OFF` — no portal calls. Upstream uses libportal only inside Flatpak, to ask
  for autostart and background permission; a native program writes its autostart entry itself.

## Notes

Effects that upstream takes from other LV2 collections (Calf, ZamAudio, MDA, x42) are not ports,
and Easy Effects marks each of them as not installed; every effect built from LSP or built in
works. The box catalogue carries no Easy Effects row, so `easyeffects` names this one program.
