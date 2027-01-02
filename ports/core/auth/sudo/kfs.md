## About

[sudo]{.idx} runs a command as root for members of `wheel`. The `kdos` subcommands that need root go
through it, and so do KDE's graphical ones, through [kdesu](#port-kdesu).

## Flags

- `--with-secure-path` — Run commands with a fixed `PATH`. Keep `/usr/local/bin` in it: `kdos` is
  linked there.
- `--without-lecture` — kdesu takes the first line ending in a colon for the prompt; the lecture
  makes every graphical root action fail as a wrong password.
- `--with-editor=/usr/bin/nvim:/usr/bin/nano` — The editors `visudo` falls back on.
- `--with-rundir=/run/sudo` — Forget passwords at a reboot.
- `--with-all-insults` — Compile them in; they stay off in `sudoers`.
- `--without-sendmail` — Send no mail.
- `--enable-zlib=system` — Use the `zlib` port.

## Patches

- `eventlog-mailer-gid.patch` — Makes the mailer's child set its group before it drops root, and exit when that fails; upstream's commit 3e474c2, for CVE-2026-35535.

## Notes

- **Dropping the patches.** A release after 1.9.17p2 carries `eventlog-mailer-gid.patch` and
  `ignore-user-tz.patch`. Repology lists CVE-2025-32462 and CVE-2025-32463 against 1.9.17p2 by
  mistake; 1.9.17p1 has the fixes.
- **Fingerprint.** `/etc/pam.d/sudo` opens with `-auth sufficient pam_fprintd.so`. The dash skips it
  when [fprintd](#port-fprintd) is not installed.
- **`sudoers.d/00-sudo` must be `0440`.** sudo refuses a policy file that others can write.
- **`/run`** is deleted from the package, which the lint refuses.
