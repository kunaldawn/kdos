## About

[Ironwail]{.idx} is a Quake engine that draws large modern maps quickly and keeps the original look.
The game data is not free: put your own `pak0.pak` and `pak1.pak` in `~/.ironwail/id1`.

## Flags

- `SDL_CONFIG='pkg-config sdl2'` — the default, `sdl2-config`, is not in
  [sdl2-compat](#port-sdl2-compat).
- `USE_CURL=0` — upstream uses cURL only to download the add-ons of the Quake re-release.
- `USE_CODEC_FLAC=1`, `USE_CODEC_OPUS=1`, `USE_CODEC_XMP=1`, `USE_CODEC_UMX=1` — music formats that
  are off by default.
- `USE_CODEC_MIKMOD=0`, `USE_CODEC_MODPLUG=0` — the makefile takes one of three tracker libraries,
  and libxmp is it.
- `STRIP=true` — skip the makefile's strip; the tree
  [keeps symbols](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

## Notes

- `make -C Misc/pak` comes first. It builds `ironwail.pak`, which replaces the prebuilt one in the
  source.
- The engine finds `ironwail.pak` beside the path it was started by. So both are in
  `/usr/lib/ironwail`, and `/usr/bin/ironwail` must stay a script, not a link.
