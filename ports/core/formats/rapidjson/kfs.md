## About
RapidJSON is a header-only C++ library for JSON. [kodi](#port-kodi), [ppsspp](#port-ppsspp),
[octave](#port-octave), [opencascade](#port-opencascade) and [curaengine](#port-curaengine) compile it
in.

## Patches
- `prettywriter-writeflags.patch` — makes `PrettyWriter` pass its flags on to `Writer`, and sets `formatOptions_` in the constructor that left it unset.

## Notes
The install copies the whole `include/rapidjson` directory. So `patch` runs with
`--no-backup-if-mismatch`, and the last line of `build.sh` stops on a stray `.orig` or `.rej`.
