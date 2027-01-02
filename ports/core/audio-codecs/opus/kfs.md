## About

[Opus]{.idx} is the speech and music codec of WebRTC calls and `.opus` files.
[pipewire](#port-pipewire), [ffmpeg](#port-ffmpeg), the GStreamer plugins,
[chromium](#port-chromium), [mumble](#port-mumble), [freerdp](#port-freerdp) and
[spice](#port-spice) use `libopus`. [libopusenc](#port-libopusenc) writes its files and
[opusfile](#port-opusfile) reads them.

## Flags

- `-flto=auto` — Link-time optimisation, for
  [a hot library](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-frandom-seed=opus` — Gives the LTO sections the same names on every build, so the objects are
  reproducible.
- `--enable-deep-plc` — Conceals lost packets with a neural network.
- `--enable-dred` — Lets an encoder add redundancy from which a decoder rebuilds speech lost in a
  burst.
- `--enable-osce` — Enhances low-bit-rate speech in the decoder with a neural network.

## Notes

The calling program turns each neural feature on: deep PLC needs a decoder complexity of 5 and OSCE
of 6, where the default is 0, and DRED needs `OPUS_SET_DRED_DURATION`. The weights are in the
release archive, so nothing is downloaded.
