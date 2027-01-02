## About

A security key as a password or second factor. It is in no PAM stack; an administrator adds the line
([Administration](../../../../docs/kdos/02-user-guide/administration.md#a-security-key-for-sudo)).

## Flags

- `--with-pam-dir=/usr/lib/security` — configure's default is Debian's directory, where PAM never
  looks.

## Notes

- The tarball's built manual pages name `/usr/local/etc`, so `build.sh` deletes them and `make`
  builds them again.
- A key is bound to the hostname. After a rename every key fails, until the PAM line names the old
  one with `origin=`.
