## About

[Cube 2: Sauerbraten]{.idx} is a fast first-person shooter, known for its in-game map editing with
several players. The port compiles the client and the server, installs the data, and leaves out the
prebuilt engines in `bin_unix/`.

## Flags

- `CXXFLAGS`, `CFLAGS` — the tree's flags, then upstream's; the makefile assigns its own, so they
  count only on the `make` line.
- `CLIENT_INCLUDES`, `CLIENT_LIBS` — given whole, because upstream's lines call `sdl2-config`, which
  [sdl2-compat](#port-sdl2-compat) does not install.
- `SERVER_LIBS` — upstream's line, with the tree's `LDFLAGS` in front; the makefile does not read
  them.

## Patches

- `placement-new.patch` — Includes `<new>` in `src/shared/tools.h` instead of defining placement `new` and `delete` again, which does not compile once `<math.h>` has brought `<new>` in.

## Notes

- The engine reads its data from the working directory. So `/usr/bin/sauerbraten` and
  `/usr/bin/sauerbraten-server` are scripts that change to `/usr/share/sauerbraten` and keep the
  player's files in `~/.sauerbraten`.
- `StartupWMClass` is `sauer_client`, the name of the executable, which SDL uses as the app id.
