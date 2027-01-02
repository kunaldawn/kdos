## About

[Kodi]{.idx} is a media centre for a television, driven by a remote, a keyboard or a game pad.

## Flags

- `-DENABLE_SSE3=OFF` — With the `SSE` and `AVX` switches after it: Kodi would otherwise read the
  build machine's processor.
- `-DENABLE_PYTHON=ON` — This and the other features are named, so that a missing library stops
  configure.
- `-DENABLE_INTERNAL_FFMPEG=ON` — Kodi needs libpostproc, which the [ffmpeg](#port-ffmpeg) port
  lacks.
- `-DENABLE_INTERNAL_FMT=ON` — Kodi does not build with the release of the [fmt](#port-fmt) port.
- `-DCROSSGUID_URL` — With the other `_URL` switches: local archives of what Kodi would download. It
  checks each against its own `*-VERSION` files.
- `-Dgroovy_SOURCE_DIR` — Groovy must be new enough for the Java of [openjdk](#port-openjdk).
- `-Wl,-z,stack-size=2097152` — musl's 128 KiB threads are too small.
- `-D_LARGEFILE64_SOURCE` — Bundled libraries call `fseeko64`, and get only these flags.
- `CMAKE_POLICY_VERSION_MINIMUM=3.5` — Exported, because PCRE's own CMake run must see it.

## Patches

- `fix-musl-incompability.patch` — Treats musl's `fpos_t` and `off64_t` like the BSDs'.
- `gcc13.patch` — Includes `<cstdint>` in five headers.
- `lfs64.patch` — Uses the plain file calls. Apply it after the musl patch.
- `fmt-imported-configs.patch` — Lets a Release build find its fmt library.
- `texturepacker-giflib6.patch` — Accepts giflib 6.
- `pcre-cmp0026.patch` — Removes a policy that CMake 4 refuses.
- `platformdefs-limits.patch` — Includes `<limits.h>` for `PATH_MAX`.

## Notes

- **`ninja crossguid` comes first.** Otherwise a parallel build can link before that library exists.
- **`appliance.xml`** stops Kodi asking its server for add-on updates.
