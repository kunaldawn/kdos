## About

`kcm-kdos-health` is the Health page, where you see whether anything on the machine needs attention
and can save a report for a bug. It is listed in Info Center beside About this System and under
System in System Settings. The port also provides the six KDOS rows of About this System itself.

The page runs `kdos doctor --json` and shows one row per check under doctor's own section
headings, then `kdos hardware --json` and shows one row per device under Devices. A row is shown as
passed, not checked on this machine, a note (a device switched off, or working in part) or needing
attention. The last is in the negative colour and named "Needs attention" to a screen reader. When
a device lacks firmware, a message over the list says how to get it. The page has these controls:

- Check Again runs both again.
- Copy to Clipboard copies the report as `kdos doctor` prints it, with the devices under it.
- A filter narrows the rows.
- Save Bug Report runs `kdos report`, which writes one redacted file into the home for an issue,
  and names that file with a Show in Folder action.

It changes nothing on the machine, so it has no Apply.

The rows of About this System are six POSIX shell scripts installed in `/usr/libexec/kdos`:

| Script | Row |
|---|---|
| `about-slot` | the A/B [slot](../../../docs/kdos/06-reference/glossary.md#slot), its version and state, from `/run/kdos/slot.json`; the slot alone from the boot entry's `kdos_slot=` when that file is absent; `Live medium` when neither names a slot and the root is an overlay |
| `about-update` | the key that verified the last update offered, and when, from `/var/lib/kdos/update.json` |
| `about-tree` | the commit and date of `/ports`, from its `TREE` stamp |
| `about-accent` | the KDOS accent, and the login screen's when it differs |
| `about-libc` | musl's version, from kpkg's record |
| `about-boxes` | how many box profiles this user has |

Each prints its label ending in a colon, since Info Center shows the label verbatim beside its own
rows, which end in one. The list that names them is `/usr/share/kdos/xdg/kcm-about-distrorc`,
shipped under `fs/`. The port is KDOS's own code with no upstream source, built with CMake against
KF6 KCMUtils, the KDE library for settings pages.

## Flags

- `-D KDE_INSTALL_LIBEXECDIR=libexec` — Sets the directory, under `/usr`, for helper programs
  that other programs run. KDOS passes it to put the about scripts in `/usr/libexec/kdos`, the
  paths `kcm-about-distrorc` names. The default from ECM (extra-cmake-modules, KDE's CMake
  helpers) for this tree's layout is `lib/libexec`, where About this System would find none of
  them.
- `-D BUILD_TESTING=OFF` — Build no tests into the package. `testing/plasmatest.sh` runs
  `healthtest` against `tests/fake-doctor`, and `testing/selftest.sh` runs
  `tests/aboutrows.sh` on a bare host.

## Notes

kinfocenter, the program behind Info Center, runs every script `ExtraSoftwareData` names twice,
on the GUI thread, and ends System Settings when one prints fewer than two lines. The GUI thread
is the one that draws the window, so a slow script freezes it. Each script therefore keeps to
these rules:

- it prints a label and a value on every machine and on every error, `Unknown` when it knows
  nothing;
- it reads only small state files and never asks podman, the
  [ESP](../../../docs/kdos/06-reference/glossary.md#esp) or the network;
- it sets its own `PATH`.

A script named in `kcm-about-distrorc` that this package does not install would print nothing, so
the two change together. `tests/aboutrows.sh` checks every row with no environment, in the
English pass, on a root with no state at all, with a read-only `/var` and with state files
written to break it, and checks that the shipped list names exactly the six scripts.

`about-update` reads `update.json` as the one line of JSON `kdos update check` writes and takes
the key and the time from the top-level `signed_by` and `verified` fields only. A quote inside a
JSON string is always escaped, so release notes or a signer's name holding the same words cannot
stand in for them; a key that is not 16 hex digits is not shown.

kinfocenter's own command-output pages use `CommandOutputContext`, which is kinfocenter's
private library: it installs no header and says it may not be linked to, and its plain text
cannot mark a failed check as one. The page keeps its shape (a program and its arguments, ready,
error and explanation, a filter, refresh) and reads doctor's JSON records instead.

Doctor exits 1 when a check warned, which is a report like any other. Only another exit status,
output that is not a report, or a `kdos` that cannot be started is shown as an error.

`kdos hardware` runs after doctor has reported, and the page is ready when both have. It exits 0
for any report, a broken device included, so another status is a failure. That is one row under
Devices saying why, since devices that cannot be read are no reason to hide doctor's checks.
