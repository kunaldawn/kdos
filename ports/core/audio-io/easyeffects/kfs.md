## About

Easy Effects applies audio effects to the sound that passes through PipeWire, the sound server.
It offers an equaliser, compressor, limiter, noise reduction, a convolver and about thirty more.
You can put them on every application's output or on the microphone, and keep presets per output
device. Version 8 is a Qt 6 and KDE Frameworks program with a Kirigami interface.

The effects come from two places:

- Most are LV2 plug-ins from [lsp-plugins](#port-lsp-plugins), loaded through
  [lilv](#port-lilv). LV2 is a standard format for audio plug-ins.
- The rest are built into the program, from [rnnoise](#port-rnnoise),
  [webrtc-audio-processing](#port-webrtc-audio-processing), [soundtouch](#port-soundtouch),
  [libbs2b](#port-libbs2b), [libmysofa](#port-libmysofa), [libebur128](#port-libebur128) and
  [zita-convolver](#port-zita-convolver).

## Flags

- `-D ENABLE_RNNOISE=ON` — builds the RNNoise noise-reduction effect. This is upstream's default.
  With it on the program links [rnnoise](#port-rnnoise), and a missing library stops the build.
- `-D ENABLE_LIBPORTAL=OFF` — builds without portal calls. Upstream uses libportal only inside
  Flatpak, to ask for autostart and background permission. A native program writes its autostart
  entry itself.

## Notes

Upstream takes some effects from other LV2 collections (Calf, ZamAudio, MDA, x42). Those
collections are not ports, and Easy Effects marks each of their effects as not installed. Every
effect built from LSP or built in works.

The box [catalogue](../../../../docs/kdos/06-reference/glossary.md#catalogue), the shipped list
of applications KDOS can build to run in a box, carries no Easy Effects row, so `easyeffects`
names this one program.
