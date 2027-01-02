## About
[minizip-ng]{.idx} is the zlib-ng project's ZIP library, with its own API and more compression methods.
[opencolorio](#port-opencolorio) links it.

## Flags
- `-DMZ_COMPAT=OFF` — the default installs a `libminizip` and `<unzip.h>` that collide with the
  [minizip](#port-minizip) port's.
- `-DMZ_ZLIB_FLAVOR=zlib` — the default takes [zlib-ng](#port-zlib-ng) when it happens to be installed.
- `-DFETCHCONTENT_SOURCE_DIR_PPMD` — points the PPMd sources at the unpacked 7-Zip tarball; minizip-ng
  would otherwise clone 7-Zip, whatever `MZ_FETCH_LIBS` says.
- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` — makes any other download an error.

## Patches
- `zstd-pkgconfig.patch` — finds zstd through pkg-config, because the [zstd](#port-zstd) port installs no CMake package; without it the zstd method is silently left out.

## Notes
The `readelf` line fails the build when `libminizip-ng.so` does not need `libzstd`.

`_7zip` in the recipe is the [7zip](#port-7zip) port's version, so that the source archive holds that
tarball once. Bump it with that port.

Keep `libppmd.a` in the package: minizip-ng's CMake targets name it.
