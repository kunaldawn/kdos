## About
PipeWire carries all sound, screencasts and cameras, and stands in for PulseAudio and JACK. [wireplumber](#port-wireplumber) connects the streams:
without it no device is found and nothing plays. See [Audio](../../../../docs/kdos/03-architecture/session.md#audio).

## Flags
- `-Db_lto=true`, `-frandom-seed=pipewire` — Link-time optimisation, with the seed that makes two builds the same.
- `-Dffmpeg=enabled`, `-Dpw-cat-ffmpeg=enabled` — Decode compressed audio; `pw-play` takes any format ffmpeg knows.
- `-Dpipewire-v4l2=disabled` — The shim looks up `openat64` and `mmap64`, which musl does not export, so every program started under it crashes.
- `-Djack-devel=true`, `-Dlibjack-path=/usr/lib` — Put PipeWire's own `libjack.so.0` and `jack.pc` where JACK programs look.
- `-Dlogind-provider=libelogind` — The default is `libsystemd`, and configure stops.
- `-Dflatpak=enabled` — Without it a Flatpak program may change devices and other programs' streams.
- `-Dsdl2=disabled` — One JACK example is built whenever SDL 2 is found, even with `-Dexamples=disabled`.
- `-Drlimits-match=@audio` — Who gets real-time priority. Upstream's `pipewire` group does not exist here, and sound would break up under load.
- `-Drlimits-memlock=4096` — In KiB. Upstream's default lets any session lock 4 GiB.
- `"-Dsession-managers=[]"` — The default builds WirePlumber from a git checkout, which needs a network.

## Notes
Set every feature on or off by name. One left on `auto` drops out without a word when its library is
missing, and a headset whose codec is gone falls back to SBC.

`jack.pc` turns on JACK in any later port that detects it, so such a port must name it on or off. See
[JACK programs on the host](../../../../docs/kdos/03-architecture/session.md#jack-programs-on-the-host).
