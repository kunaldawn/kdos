## About
The compiler for C, C++ and Fortran, and its runtime libraries. It is the last port of `20_selfhost`, where
the bootstrap's GCC builds it; see
[The toolchain rebuilt as packages](../../../../docs/kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost).

## Flags
- `--disable-bootstrap` — Compile once, not three times.
- `--without-zstd` — zstd does not exist yet in `20_selfhost`. Keep it off in every phase.
- `--without-isl` — isl is not a port.
- `--disable-multilib` — No 32-bit libraries.
- `--enable-default-pie`, `--enable-default-ssp` — Harden every program, even when a port drops `CFLAGS`.
- `CFLAGS_FOR_TARGET` — Unset, configure adds `-g`. The `-std=` is cut out, because each library picks its
  own. `CXXFLAGS_FOR_TARGET` and `LDFLAGS_FOR_TARGET` pass the tree's flags too.

## Patches
- `t-linux64-lib.patch` — Installs the libraries in `/usr/lib` and not `/usr/lib64`.

## Notes
- `postinstall.sh` removes the bootstrap's compiler. `gccinstall.info` is deleted from the package because the
  hook removes that path too, and `kpkg check` would fail.
- The manual pages come from the source: perl and texinfo are not built yet.
- `strip` is needed: libgcc takes `-g` after every flag, and every program would carry its DWARF.
- gdb reads `libstdc++.so.6.*-gdb.py` only from `/usr/share/gdb/auto-load`.
- `facet_dev` is part of the recipe hash. A change rebuilds every port that depends on gcc.
