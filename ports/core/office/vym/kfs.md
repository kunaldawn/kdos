## About

VYM (View Your Mind) draws mind maps, with notes, links and tasks.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Git=ON` — Upstream asks git for the branch name, and outside a checkout
  the empty answer stops CMake.

## Notes

- **`/etc/xdg/InSilmaril/vym.conf` turns off the check for news and updates.** It would send the author's
  server a random identifier, and packages bring the updates.
- **VYM runs `/usr/bin/zip` and `/usr/bin/unzip`** to save and open a map.
