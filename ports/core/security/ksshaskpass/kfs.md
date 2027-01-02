## About
Asks for an SSH key's passphrase in a window, when OpenSSH or Git has no terminal to ask on. It can keep
the passphrase in the wallet, through [qtkeychain](#port-qtkeychain).

## Notes
The Plasma session sets `SSH_ASKPASS` to it in `/usr/share/kdos/xdg/plasma-workspace/env/kdos.sh`.
`SSH_ASKPASS_REQUIRE` stays unset, so `ssh` in a terminal still asks there.
