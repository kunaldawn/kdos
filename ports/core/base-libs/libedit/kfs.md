## About
libedit is the NetBSD [line editor]{.idx}: history, editing keys and completion at a prompt, with a
readline-compatible interface. `lldb`, which cannot use readline, needs it. OpenSSH's `sftp`,
chrony and xfsprogs link it too.

## Notes
- **configure stops without `tgetent`**, which comes from [ncurses](#port-ncurses).
- **The version is the upstream date.** Upstream's files are `libedit-<date>-<api>`; move `_api` with it.
