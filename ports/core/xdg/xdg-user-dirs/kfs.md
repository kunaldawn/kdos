## About
Makes the Desktop, Downloads, Documents and other folders at each Plasma login, and records where they are.

## Flags
- `-Dnls=false` — The folders have English names in every locale.

## Notes
- `/etc/skel` must ship no `user-dirs.dirs`. A copied file names folders a new home lacks, and every one is then set to
  `$HOME`.
- `build.sh` removes the systemd unit, which the package lint refuses. The entry in `/etc/xdg/autostart` does the work.
- With GNU gettext's `<libintl.h>` in place of musl's, the link fails without `-lintl`.
