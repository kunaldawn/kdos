# Security policy

## Supported releases

Only the newest KDOS release receives security fixes. A machine on an older release updates to the
newest in place, with Discover or `sudo kdos update apply`, and keeps its files and settings.

| Release | Security fixes |
|---|---|
| 0.4, and its point releases | Yes |
| 0.3 | No: update to 0.4 |
| 0.2, 0.1 | No: install 0.4 |

## Reporting a vulnerability

Report it privately, through GitHub's
[private vulnerability reporting](https://github.com/kunaldawn/kdos/security/advisories/new)
(the repository's **Security** tab, then **Report a vulnerability**). Never open a public issue, a
discussion or a pull request for one: those are public the moment they are posted.

Say:

- which release, and whether the machine was the live ISO or installed (`kdos version` prints the
  release);
- what an attacker needs first: a local account, membership of `wheel`, a boxed application, a
  machine on the same network, a file the user opens, physical access;
- what they get, and the steps that show it;
- whether you have told anyone else, and when you intend to publish.

The report and everything said about it stay private until a fix is published. You are credited in
the advisory and the release notes unless you ask not to be.

## What counts

KDOS's own code and configuration are in scope: everything under `src/` and `fs/`, the recipes and
patches under `ports/`, the update path (the signed ports tree, the release index, the binhost and
slot images, and what `kdos update` and `kdos-bootctl` do with them), the root daemons and their
sockets, the boxes, and the installer.

A vulnerability in a program KDOS ports from upstream belongs to that program's own project. Report
it there, and tell KDOS too when KDOS ships an affected version and nobody has fixed it yet;
`kdos cve` lists the known vulnerabilities in the versions a machine runs.

Some protections are absent by design, and their absence is not a vulnerability: no Secure Boot or
verified boot, no mandatory access control, a box that shares your home folder, a live medium with
known passwords. The KDOS book lists each of them, with the reason, in
[What is not protected](docs/kdos/03-architecture/security-model.md#what-is-not-protected).

## How fixes ship

A security fix ships as a point release of the newest release (0.4.1 after 0.4): a new tag, with its
own packages and slot image, signed with the release key `ccb53bac7fdba3cd` and the binhost key
`68d153e8bd271d30`. `kdos update` offers it on every installed machine the way it offers any
release, and Discover shows it as an update. A published release's files are never replaced, so a
download that verified once verifies the same forever. The point release's notes name the advisory.

Updates are never installed automatically: a machine takes the fix when someone applies it. See
[Signed updates](docs/kdos/03-architecture/security-model.md#signed-updates) for how a machine
checks what it downloads.
