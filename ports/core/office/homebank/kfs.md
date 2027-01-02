## About
A program for personal finances: accounts, budgets, scheduled transactions and reports. It imports QIF
and CSV, and OFX through [libofx](#port-libofx).

## Flags
- `--with-ofx` — It does not make libofx required: without `libofx.h`, configure drops the import with
  only a message.

## Patches
- `homebank-theme-files.patch` — Adds two icon theme files that the makefiles install and the release leaves out.

## Notes
- The two `test` lines fail the build when a file of the patch is not installed.
- `build.sh` writes the menu entry. `StartupWMClass` must stay `fr.free.mdoyen.HomeBank`, the window's
  app_id, which the entry's file name does not match.
