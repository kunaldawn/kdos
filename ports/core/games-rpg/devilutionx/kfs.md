## About
[DevilutionX]{.idx} is an engine for Diablo and Hellfire. The player brings `DIABDAT.MPQ`, which cannot
be shipped. Each game has a menu entry.

## Flags
- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` — makes a dependency that is not in `dist/` an error, not a
  download.
- `-DDISABLE_LTO=ON` — upstream links a release build with link-time optimisation.
- `-DDISABLE_ZERO_TIER=ON` — leaves out multiplayer through ZeroTier's servers; play over TCP stays.
- `-DBUILD_ASSETS_MPQ=OFF` — making `devilutionx.mpq` needs `smpq`, which is not a port, so the prebuilt
  one is installed.
- `-DDEVILUTIONX_SYSTEM_SDL2=ON` — this and the other `_SYSTEM_` switches that are `ON` link the ports;
  the source release bundles them otherwise.
- `-DDEVILUTIONX_SYSTEM_LIBFMT=OFF` — this release is written for its bundled fmt 10.

## Notes
Use upstream's fully vendored source. The other archives have no `dist/`, and the build has no network.
