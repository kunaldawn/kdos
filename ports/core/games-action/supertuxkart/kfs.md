## About

[SuperTuxKart]{.idx} is a 3D kart racer, for one machine or over the network. This port is the
program; the karts, tracks and music are [stk-assets](#port-stk-assets).

## Flags

- `-DCHECK_ASSETS=OFF` — do not check at configure time that the karts and tracks are there.
- `-DBUILD_RECORDER=OFF` — no video recorder, whose library is not a port.

## Patches

- `offline-default.patch` — makes "not allowed" the default of the Internet setting, so the game does not ask on its first start.

## Notes

`build.sh` deletes seven directories of `data/`, because [stk-assets](#port-stk-assets) installs them
and kpkg refuses a file two packages claim. Keep the list the same as in `stk-assets/build.sh`, and
bump both ports together.

The `rmdir` lines stop the build when upstream installs a new file under `/usr/include` or
`/usr/lib`. Look at what it is before you remove it.

`build.sh` deletes the `.po` files itself: the game reads them at run time, and kpkg removes only
compiled catalogues.
