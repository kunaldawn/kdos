## About

libmikmod plays [tracker modules]{.idx}: MOD, S3M, XM, IT and others. [kdos-bb](#port-kdos-bb) plays
its music with it, and cmus and mpd link it.

## Flags

- `--disable-alldrv` — turn off every output, so that only the ones named after it are built: ALSA,
  and the drivers that write to a file or a pipe.
- `--enable-threads` — lock the library's calls; kdos-bb runs
  [the mixer on its own thread](../../../../docs/kdos/04-programs/kdos-bb.md#the-mixer-runs-on-its-own-thread).
- `--disable-dl` — link `libasound` instead of loading it at run time.

## Patches

- `alsa-nonblocking-update.patch` — Keeps the ALSA stream non-blocking and limits `ALSA_Update()` to eight periods, so that `MikMod_Update()` never waits and a program's animation does not stop.
- `alsa-null-close.patch` — Closes the PCM only when it was opened; otherwise `MikMod_Init()` aborts on a machine with no usable `default` device.

## Notes

- Without `--disable-dl`, a libasound that does not load makes libmikmod take the next driver. That
  is the WAV writer, and the music goes into `music.wav`.
- The driver always opens the device `default`. What that is on a bare console is in
  [Audio on a bare console](../../../../docs/kdos/04-programs/kdos-bb.md#audio-on-a-bare-console).
