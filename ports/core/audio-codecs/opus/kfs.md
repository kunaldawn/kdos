## About
[Opus]{.idx} is an audio codec: a method for compressing sound so that it takes less space to
store or send, and for turning it back into sound. The IETF, the body that publishes the
internet's standards, defines it for speech and music, from narrowband voice to full-band
stereo. It is the codec of WebRTC calls and of `.opus` files.

This port is the reference library, `libopus`. [pipewire](#port-pipewire),
[ffmpeg](#port-ffmpeg), the GStreamer plugins, [chromium](#port-chromium),
[mumble](#port-mumble), [freerdp](#port-freerdp) and [spice](#port-spice) encode and decode
through it. [libopusenc](#port-libopusenc) writes Opus files on top of it and
[opusfile](#port-opusfile) reads them.

Opus is one of the tree's hot libraries: code that most of the desktop's time is spent in. The
tree builds those with link-time optimisation, which optimises the whole library at once when it
is linked instead of one source file at a time (see
[Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port)).

## Flags
- `-flto=auto` — compile and link with link-time optimisation. The flag is in both `CFLAGS` (the
  compiler's options) and `LDFLAGS` (the linker's options).
- `-frandom-seed=opus` — fix the seed GCC uses to name each object file's `.gnu.lto_*` sections.
  With a fixed seed the objects are the same bytes on every build.
- `--enable-deep-plc` — conceal lost packets with a neural network instead of the classic
  concealment, in SILK frames and in CELT frames alike. Packet loss concealment (PLC) fills the
  gap in the sound when a packet does not arrive. SILK and CELT are the two coders inside Opus,
  the first made for speech and the second for music.
- `--enable-dred` — build Deep REDundancy. An encoder can add neural redundancy to a stream, and
  a decoder rebuilds from it the speech lost in a burst of dropped packets.
- `--enable-osce` — enhance low-bit-rate SILK speech in the decoder with a neural network. It
  also builds the blind bandwidth extension, which widens 16 kHz SILK speech to full band.
- `--disable-doc` — with `--disable-extra-programs`: build no API reference and no demo and test
  programs.

## Notes
All three neural features are off by upstream's default. Their model weights ship in the release
archive as C sources under `dnn/`, so the build downloads nothing. What they cost is the size of
the weights in `libopus`.

A program that calls the library turns each feature on itself:

- The decoder uses deep PLC from a complexity of 5 and OSCE from 6. Both are set with
  `OPUS_SET_COMPLEXITY`, whose decoder default is 0.
- The bandwidth extension needs a complexity of 4 and `OPUS_SET_OSCE_BWE` as well.
- The encoder adds DRED only when the caller sets `OPUS_SET_DRED_DURATION`.

A caller that asks for none of them encodes and decodes as it would with a library built without
them.
