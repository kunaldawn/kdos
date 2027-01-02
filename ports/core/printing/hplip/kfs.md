## About

[HPLIP]{.idx} prints and scans on HP devices that need HP's own driver. The `hp-*` tools and HP's closed
plugin are left out; [foo2zjs](#port-foo2zjs) covers many small LaserJets that want it.

## Flags

- `save_CFLAGS="$CFLAGS"` — configure restores `CFLAGS` from it and never sets it, so the flags would be empty.
- `GNUMAKEFLAGS="CFLAGS=-std=c++11"` — a helper passes `CFLAGS` to `g++`; configure empties `MAKEFLAGS`.
- `--disable-imageProcessor-build` — it is a closed object.

## Patches

- `fix-memmove.patch` — `memmove` for an overlapping copy.
- `disable_upgrade.patch` — stops HP's self-update.
- `no-empty-glob.patch` — skips a pattern that matches no file.
- `types-musl.patch` — integer types that musl does not name.
- `add-cast.patch` — a missing cast.
- `add-const-to-cast.patch` — `const` in casts.
- `add-missing-prototypes.patch` — five prototypes.
- `add-missing-type-to-variable-decl.patch` — a missing `int`.
- `dont-return-value-from-void-func.patch` — a `void` function returned a value.
- `fix-func-decl-missing-arg.patch` — a missing parameter.
- `use-correct-macro.patch` — `DBG`, not `_DBG`.
- `hplip-no-urlopener.patch` — Python has no `URLopener`; the import fails without this.

## Notes

- The archive holds closed objects (`libImageProcessor`, `hbpl1-*`, `lj-*`). `build.sh` fails if one is
  in the package.
- `/etc/sane.d/dll.conf` belongs to [sane-backends](#port-sane-backends). This port writes
  `dll.d/hpaio`.
- The install races in parallel, hence `-j1`.
