## About

ksshaskpass asks you for the passphrase of an SSH key in a window. OpenSSH runs it when a program
asks for a key's passphrase and there is no terminal to ask on: `ssh-add` started at login, or
`ssh` or `git` started from a launcher.

It shows a Qt dialog and answers the prompt on its standard output. It can also keep the
passphrase in the session's secret store through [qtkeychain](#port-qtkeychain), so the next
prompt for the same key is answered without asking.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — make [kdoctools](#port-kdoctools) a required
  package. The manual page `ksshaskpass(1)` is built through kdoctools. Upstream looks for
  kdoctools as optional, and skips the manual page with only a CMake warning when it is missing.
- `-D KF_SKIP_PO_PROCESSING=ON` — skip building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**When the dialog appears.** OpenSSH runs the program named by the environment variable
`SSH_ASKPASS` when it has no terminal to ask on and either `DISPLAY` or `WAYLAND_DISPLAY` is set.
The Plasma session sets both, so a key added from a launcher or an autostart entry is asked for in
this dialog. Two values of a second variable widen that:

- With `SSH_ASKPASS_REQUIRE=prefer`, OpenSSH asks through the dialog even when it has a terminal.
- With `force`, it asks through the dialog even when no display is set.

Git runs the same program for its own prompts when `GIT_ASKPASS` and `core.askPass` are unset.

**What KDOS sets.** The Plasma session's environment script,
`/usr/share/kdos/xdg/plasma-workspace/env/kdos.sh`, sets `SSH_ASKPASS=/usr/bin/ksshaskpass` when
nothing has set it. It leaves `SSH_ASKPASS_REQUIRE` unset, so `ssh` in a terminal still asks
there.

**The desktop entry.** The install puts a hidden desktop entry, `org.kde.ksshaskpass.desktop`, in
`/usr/share/applications`. It gives the prompt's window its name and icon, and it is not a
launcher.

**Where the passphrase is kept.** qtkeychain keeps a passphrase in the session's secret store,
which in the Plasma session is `ksecretd` from [kwallet](#port-kwallet).
