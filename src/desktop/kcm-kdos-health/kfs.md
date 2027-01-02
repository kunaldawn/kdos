## About

The Health page shows what `kdos doctor` and `kdos hardware` found, and saves a bug report. See
[Health](../../../docs/kdos/04-programs/kdos-settings.md#health). The port also has the scripts behind
KDOS's rows in About this System.

## Flags

- `-D KDE_INSTALL_LIBEXECDIR=libexec` — puts the scripts in `/usr/libexec/kdos`; anywhere else, About this System finds none of them.

## Notes

- Info Center runs each `about-*` script twice while its window waits, and System Settings ends when one
  prints fewer than two lines. So a script prints a label and a value on every error, sets its own
  `PATH`, reads only small files, and never asks podman, the ESP or the network.
- `fs/usr/share/kdos/xdg/kcm-about-distrorc` names the scripts. Change the two together;
  `tests/aboutrows.sh` compares them.
- `about-update` reads only the top-level `signed_by` and `verified` of `update.json`. Release notes can
  hold the same words.
- Doctor exits 1 when a check warned. That is a report like any other; another status is an error.
- A failed `kdos hardware` is one row under Devices, and doctor's checks stay.
- Do not use kinfocenter's `CommandOutputContext`. It is private, and its plain text cannot mark a check
  as failed.
