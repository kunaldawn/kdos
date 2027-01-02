## About

[GameMode]{.idx} sets the machine for speed while a game runs: the `performance` CPU governor, a
higher I/O priority, no split-lock mitigation and no screen blanking. A game asks for it itself, or
you start it with `gamemoderun <game>`. It is in the `gaming` group.

## Flags

- `-Dwith-sd-bus-provider=basu` — Talks to the session bus through [basu](#port-basu), a choice the
  patch adds.
- `-Dwith-privileged-group=gamemode` — Installs the polkit actions of the four helpers. With an
  empty group upstream installs none, and each helper asks for a password.
- `-Dwith-pam-renicing=false` — Installs no PAM limits file, which matters only with `renice=` set
  in `gamemode.ini`.
- `-Dwith-examples=false` — Builds no test program.
- `--wrap-mode=nofallback` — Links the [inih](#port-inih) port, not the copy under `subprojects/`.

## Notes

`build.sh` deletes upstream's polkit rules file, which grants the helpers to a `gamemode` group that
KDOS does not have. `50-kdos.rules` grants the governor, core and split-lock helpers to `wheel` at
the machine instead; see
[the security model](../../../../docs/kdos/03-architecture/security-model.md#what-50-kdosrules-changes).
The GPU clock helper stays refused.

The grant works only while polkit sees `gamemoded` in the user's active session.
