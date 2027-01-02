## About

`locate` finds files by name in an index that `updatedb` builds. KDOS keeps an index for each user,
with no setgid program; see
[No setgid binaries](../../../../docs/kdos/03-architecture/security-model.md#no-setgid-binaries-and-a-per-user-locate-index).

## Patches

- `musl-statx.patch` — Leaves out `<linux/stat.h>`, which defines `struct statx` a second time on musl.
- `locate-path-replaces-default.patch` — Makes `LOCATE_PATH` replace the system database; plocate exits on the first one it cannot open, so every search would fail.

## Notes

- **The tarball has no top directory.** kpkg strips one anyway, so `build.sh` unpacks the source
  again.
- **The install makes `plocate` setgid** and creates `/var/lib/plocate`. `build.sh` undoes both, and
  the image has no `plocate` group.
- **`kdos-updatedb` must pass `--require-visibility no`.** Otherwise `updatedb` prints
  `Unknown group plocate` and writes no index.
- **[liburing](#port-liburing)** must be in `depends`. Without it plocate is built slower and says
  nothing.
