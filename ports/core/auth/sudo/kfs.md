## About

[sudo]{.idx} runs a command as root, the administrator account, or as another user, when the
policy in `/etc/sudoers` allows it. It asks for the caller's own password and logs each command
with its arguments.

It is how KDOS is administered from the session. Members of the `wheel` group may run anything,
and the `kdos` subcommands that need root, such as `kdos clone`, are run through it. sudo
authenticates through PAM, the library that checks a password using modules named in a
configuration file, so a finger on an enrolled reader is accepted before the password is asked.

## Flags

- `--libexecdir=/usr/lib` — Installs the helpers and plug-ins (`sesh`, `sudo_noexec.so`,
  `sudoers.so` and the rest) under `/usr/lib/sudo` instead of `/usr/libexec/sudo`. `sudo`'s own
  `configure` puts the configuration in `/etc` whatever the prefix, so no `--sysconfdir` is
  needed.
- `--with-secure-path` — Runs every command with a set `PATH`, the list of directories searched
  for a command, instead of the caller's. The compiled-in value starts with
  `/usr/local/sbin:/usr/local/bin`, and the file `build.sh` writes in `/etc/sudoers.d` sets the
  same list without `/sbin` and `/bin`. `/usr/local` has to stay on the list: `kdos-tools` links
  `kdos` and its other commands into `/usr/local/bin`, and `sudo kdos clone` finds nothing on a
  path without it.
- `--with-all-insults` — Compiles in every insult set, the mocking replies sudo can give to a
  wrong password. They have an effect only when `insults` is enabled in `sudoers`, which nothing
  here does.
- `--with-env-editor` — Lets `visudo` and `sudoedit` take the editor from the environment
  variables `SUDO_EDITOR`, `VISUAL` or `EDITOR`. This is also upstream's default. The shipped
  `sudoers.d` file adds the three to `env_keep` so they survive into the command's environment.
- `--with-editor=/usr/bin/nvim:/usr/bin/nano` — The editors to fall back on, in order, when none
  of those variables names one. Both are ports.
- `--with-rundir=/run/sudo` — Where sudo keeps the time stamps that let a second `sudo` skip the
  password. The directory is on a tmpfs, a file system held in memory, so the time stamps do not
  survive a reboot.
- `--with-vardir=/var/lib/sudo` — Where the files that should survive a reboot go.
- `--without-lecture` — Prints no first-use lecture before the password prompt. KDE's
  [kdesu](#port-kdesu), which asks for the password in a window, drives `sudo` on a
  pseudo-terminal. It takes the first line ending in a colon with nothing after it for the
  prompt. The lecture's lines in front of that line break the exchange, so every graphical root
  action, KSystemLog from the launcher among them, is refused as a wrong password. sudo records
  a lecture as seen only after a password is accepted, so an account that never ran `sudo` in a
  terminal would be refused for ever.
- `--with-passprompt="[sudo] password for %p: "` — The prompt, naming the user whose password is
  wanted.
- `--with-pam` — Authenticates through PAM, using the service file `/etc/pam.d/sudo`.
- `--enable-zlib=system` — Compresses I/O logs, sudo's recordings of a command's input and
  output, with the system `zlib` rather than sudo's bundled copy.
- `--enable-openssl` — Takes TLS and the SHA-2 digests from OpenSSL.
- `--without-sendmail` — Sends no mail at all. sudo would otherwise mail the administrator about
  events such as a user who is not in `sudoers` running it.

## Patches

- `eventlog-mailer-gid.patch` — Changes the child process that runs the mailer. The child sets its group, and its supplementary groups, to the mail user's before it switches to that user, and it exits when any of these calls fails instead of running the mailer anyway. `eventlog_set_mailuid()` becomes `eventlog_set_mailuser()`, taking a group ID beside the user ID. It is upstream's commit 3e474c2, the fix for CVE-2026-35535.

## Notes

- **Every advisory repology matches against 1.9.17p2 is fixed here.** Repology is a site that
  tracks package versions and matches them against published security advisories.
  CVE-2026-35535 is `eventlog-mailer-gid.patch`. `ignore-user-tz.patch`, upstream's two commits
  as Alpine carries them, fixes CVE-2026-96512. With it sudo does not read the caller's `TZ`,
  the time-zone variable, which would otherwise shift the window of a `NOTBEFORE` or `NOTAFTER`
  rule written without a trailing `Z`. CVE-2025-32462 and CVE-2025-32463 are fixed in 1.9.17p1.
  Repology's range for them, before 1.9.17, matches 1.9.17p2 only because it sorts a `p` release
  before the release it patches. A release past 1.9.17p2 carries both patches.
- **The PAM file tries the finger first.** `/etc/pam.d/sudo` opens with
  `-auth sufficient pam_fprintd.so`. The leading dash skips the line where `fprintd`, the
  fingerprint service, is not installed. A refused or absent finger falls through to the
  password in `system-auth`.
- **`/run` is removed from the package.** `make install` creates `/run/sudo`, and the
  [package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint) refuses
  `run` in a port's payload. sudo creates the directory at run time.
- **The `sudoers.d` file is mode 0440,** readable by root and its group and writable by nobody,
  which is the mode of sudo's own `sudoers`. sudo refuses a policy file that anyone but root can
  write.
- `sudo` is one of the [setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
