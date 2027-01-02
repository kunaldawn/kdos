## About

`kdos-about` is the About KDOS window: the release, the licence of every installed package, and the
projects KDOS is made from. What each page shows is in
[About KDOS](../../../docs/kdos/04-programs/kdos-settings.md#about-kdos).

## Notes

- **The window keeps no data of its own.** It reads `kdos version --json`, `kpkg list --json --long` and
  the files under `/usr/share/licenses`. A value one of them leaves null has no row.
- **A licence text is read only from under `/usr/share/licenses`**, links followed first, and drawn as
  plain text. A label left to guess the format would draw a file's markup and fetch its images.
- **`data/credits.tsv`** is the whole Credits page. A row names a port, and `testing/selftest.sh` fails
  when that port is gone or has another homepage.
- **`data/kcm_external_kdos_about.desktop` is installed twice**, because System Settings and Info Center
  each read only their own `externalmodules` directory.
