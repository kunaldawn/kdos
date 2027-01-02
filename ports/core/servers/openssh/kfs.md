## About
OpenSSH logs in to other machines and copies files over an encrypted connection. Its server, `sshd`,
[ships turned off](../../../../docs/kfs/16-wiki/ssh-server.md).

## Flags
- `--with-security-key-builtin` — uses keys on a hardware token through [libfido2](#port-libfido2).
- `--with-privsep-path=/var/lib/sshd` — must be the empty directory that `build.sh` makes.

## Notes
Keep [libmd](#port-libmd) in `depends`. configure links it whenever it is installed, with no switch.

Do not start `ssh-agent` from the login shell: it would outlive the session, and each login would add
another. It is a
[user service](../../../../docs/kdos/03-architecture/session.md#the-users-services), and `build.sh`
only sets `SSH_AUTH_SOCK`.
