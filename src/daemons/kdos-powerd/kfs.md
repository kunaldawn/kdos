## About

`kdos-powerd` changes a few settings that belong to root when the desktop asks: which services the
firewall lets in, the accent and splash shown before the login, and starting Samba. The `kdos`
command reaches it on a socket and System Settings on the system bus. The rules are in
[kdos-powerd](../../../docs/kdos/04-programs/daemons.md#kdos-powerd).

## Notes

One binary has two names, and the name decides what it does: keep the link `/usr/bin/kdos-power`,
which is the client.

Ship no D-Bus activation file. The bus would start a second copy, outside the supervisor, for a
caller that came early.

Answer the socket before the bus is there, and keep trying the bus. The `kdos` command must reach
the firewall on a machine whose system bus is down.

Check an accent against `libkcolor`'s own list and never a copy of it: any user in the active
session can make that call.

Every firewall counter starts with `fib saddr type != local`. Without it the machine's own KDE
Connect broadcast counts as a phone at every boot.

The login screen's files are copied by a child running as the `sddm` account. Never write them as
root into a home another account owns.

It runs `nft`, `kdos-bootctl`, `loginctl` and the Samba and sshd scripts from other ports. None is
in `depends`, and a missing one stops only its own verb.
