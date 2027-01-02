## About
GNU Bash is the interactive shell of `root` and `kdos`, and it is also `/bin/sh`.
[kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg) runs every recipe's `build.sh` in it,
and the boot and service scripts use it too. It replaces the copy
[the bootstrap](#03-bootstrap-080-bash) built.

## Flags
- `-DSYS_BASHRC` — Read `/etc/bash.bashrc`, which KDOS ships, in every interactive shell. Upstream
  leaves this off.
- `--with-curses` — Take the terminal functions from ncurses, not a termcap library.
- `--with-installed-readline` — Link the [readline](#port-readline) port, not the copy in the
  source.
- `--without-bash-malloc` — Use musl's `malloc`, not the allocator in the source.

## Notes
Upstream publishes fixes as the numbered patches `bash<ver>-NNN`. Each is a `source =` of its own,
and `build.sh` applies them in order.

`/bin/sh` is Bash, so a script that works here may still use something that a strict POSIX shell
refuses.
