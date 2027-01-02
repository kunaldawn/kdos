## About
[baresip]{.idx} is a SIP softphone for the terminal, with voice and video calls. Its desktop entry,
`Telephone`, opens it in one. It is built on [libre](#port-libre).

## Flags
- `-DDEFAULT_AUDIO_DEVICE=pipewire,default` — Compile in PipeWire, not ALSA. It also decides which
  sound module the first-run configuration loads.
- `-DMODULES` — Name the modules to build. By default the set follows whatever libraries are
  installed.

## Patches
- `default-modules.patch` — Loads the `opus`, `avcodec`, `vp8`, `vp9` and `sdl` modules in the
  first-run configuration. Without them a new user has only G.711 sound and no video.

## Notes
A module whose library is missing is skipped without an error. When you add one to `MODULES`, add
its library to `depends`.

Do not add `aptx` or `webrtc_aec`. They look for `libopenaptx` and `webrtc-audio-processing-1`,
which the tree does not have.

baresip stops at start-up when a configured module is not installed. So the modules in the patch
must stay in `MODULES`.

`Terminal=true` in the desktop entry is needed: the interface reads keys from the terminal.
