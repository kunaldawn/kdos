## About

OpenRCT2 is a new engine for RollerCoaster Tycoon 2. It needs your own copy of that game or of RCT
Classic, and asks where it is at the first start.

## Flags

- `-DJSON_HAS_FILESYSTEM=0`, `-DJSON_HAS_EXPERIMENTAL_FILESYSTEM=0` — OpenRCT2 compiles with
  `-fno-char8_t`, and [nlohmann-json](#port-nlohmann-json)'s path conversions need `char8_t`.
- `-DDOWNLOAD_OBJECTS=OFF` — With the other `DOWNLOAD_` switches: the build has no network, and the
  asset sets are sources.
- `-DDISABLE_HTTP=ON` — Leave out the public server list and the downloads in the game. Play over a
  direct address stays.
- `-DDISABLE_VERSION_CHECKER=ON`, `-DDISABLE_DISCORD_RPC=ON` — Ask for no releases, and report
  nothing to Discord.

## Patches

- `Werror.patch` — Removes an unconditional `-Werror`.

## Notes

**Move the asset sets with the engine.** `_objects`, `_titles`, `_sfx` and `_music`, and their
hashes, are the ones in upstream's `assets.json`. `build.sh` unpacks them into `data/` before the
build, and the install copies `data/` whole.
