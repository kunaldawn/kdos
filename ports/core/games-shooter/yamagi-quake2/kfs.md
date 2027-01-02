## About

[Yamagi Quake II]{.idx} is a Quake II engine: the client `quake2` and the server `q2ded`. The game
data is not free. Copy your own `baseq2`, with `pak0.pak`, into `/usr/share/games/quake2/baseq2`.

## Flags

- `-D_LARGEFILE64_SOURCE` — the bundled minizip calls `fopen64`, which musl otherwise hides.
- `WITH_EXECINFO=no` — no crash backtrace; musl has no `execinfo.h`.
- `WITH_RPATH=no` — no `$ORIGIN/lib` run path.
- `WITH_SYSTEMWIDE=yes`, `WITH_SYSTEMDIR=/usr/share/games/quake2` — also look for game data there;
  off by default.

## Notes

- The engine loads its `ref_*.so` renderers from its executable's own directory only. Keep the whole
  `release/` tree in `/usr/lib/yamagi-quake2`; the links in `/usr/bin` work because it reads
  `/proc/self/exe`.
- [openal-soft](#port-openal-soft) and [curl](#port-curl) are loaded at run time, so they must stay
  in `depends`.
- The desktop entry is `NoDisplay=true`: without the data the engine exits and shows no window.
  Start the game with `quake2`.
