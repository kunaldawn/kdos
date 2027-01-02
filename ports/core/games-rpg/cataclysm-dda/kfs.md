## About
[Cataclysm: Dark Days Ahead]{.idx} is a turn-based survival roguelike. The port builds the SDL2 version
with tiles and sound, `cataclysm-tiles`, and `zzip`, which compresses save files.

## Flags
- `WARNINGS` — replaces upstream's list, which has `-Werror`.
- `RELEASE=1` — the default is a debug build.
- `LOCALIZE=0` — builds without gettext and translations.
- `USE_XDG_DIR=1` — keeps saves and settings in the XDG directories.
- `BACKTRACE=0` — the backtrace needs `execinfo.h`, which musl does not have.
- `ASTYLE=0` — with `LINTJSON=0`, skips checks that a release build runs first; `astyle` is not a port.

## Patches
- `flatbuffers.patch` — makes the bundled FlatBuffers parse numbers with `strtoll` and not `strtoll_l`, which musl does not have.
- `make.patch` — uses `install -m` and `cp -R` in the install rules.
- `pathmax.patch` — defines `PATH_MAX` in the bundled zstd.
- `zzip-ldflags.patch` — links `zzip` with the tree's `LDFLAGS`; without them the package lint warns.

## Notes
Give `make install` the same variables as the build, as the `mk` function does. Without `TILES=1` and
`SOUND=1` it leaves the tiles and sounds out.
