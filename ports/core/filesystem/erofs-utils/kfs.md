## About

erofs-utils makes and checks [EROFS]{.idx} images. Every KDOS [pack]{.idx} is one, made by
[kdos-pack](#port-kdos-pack).

## Flags

- `--with-libzstd` — Packs are compressed with zstd; `auto` would build without it.
- `--without-xxhash` — With the five after it, stops configure linking a library `depends` does not
  name.
- `--without-uuid` — Uses its own UUID code; configure stops otherwise.

## Notes

The source is a git snapshot with no `configure`, so `autoreconf` runs first.
