## About

Pioneer is a space game of trade and combat across the Milky Way.

## Flags

- `-DUSE_SYSTEM_LIBGLEW=ON` — With the bundled GLEW the game does not start on Wayland.
- `-DCMAKE_IGNORE_PATH='/usr/lib/cmake/glew;/usr/lib64/cmake/glew;/lib/cmake/glew;/lib64/cmake/glew'` — Hide GLEW's own CMake package, which stops configure. All four paths lead to it.
- `-DUSE_SYSTEM_LIBLUA=OFF` — The scripts are written for the bundled Lua 5.2.
- `-DUSE_SSE42=OFF` — Upstream's default stops the game on an older processor.
- `-DBUILD_WITH_OPENAL=ON` — Stop when OpenAL is missing; the game would have SDL sound only.
- `-DWITH_DEVKEYS=OFF` — Leave out the developers' key bindings.

## Patches

- `musl-select.patch` — Includes `<sys/select.h>` in the bundled nanosockets.
- `cstdint.patch` — Includes `<cstdint>` in `src/DateTime.h`.

## Notes

- **Keep `ninja build-data`.** It compiles the models, and the install copies only compiled ones.
  Without it the game has no ships.
- **The tools** `editor`, `modelcompiler` and `savegamedump` get the prefix `pioneer-`, because
  their names are too common for `/usr/bin`.
- **Translations** are JSON files, which kpkg does not recognise, so `build.sh` deletes them.
