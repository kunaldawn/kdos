## About

PortAudio is a library to record and play sound. Audacity, Tenacity, LMMS, GNU Radio and fldigi are
among the ports that link it. It reaches PipeWire through ALSA and JACK.

## Notes

- configure drops the JACK half silently when it finds no `jack` module, so `build.sh` checks the
  Makefile for it. The port builds after [pipewire](#port-pipewire), which installs that library.
- Keep `-j1`: the C++ binding can otherwise link before `libportaudio` is written.
