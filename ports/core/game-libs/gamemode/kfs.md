## About

[GameMode]{.idx} asks the system for more performance while a game runs, and gives it back when the
game ends. A game linked against `libgamemode`, or started as `gamemoderun <game>`, registers with
`gamemoded`, a per-user daemon on the session bus, which switches the CPU governor to
`performance`, raises the game's I/O priority, turns off the kernel's split-lock mitigation and
keeps the screen from blanking, then undoes each. `gamemoded -s` prints whether it is active, and
`gamemodelist` lists the processes that asked for it. The daemon is started by the session bus on
the first request, through `com.feralinteractive.GameMode.service`, and is in the `gaming` group
(`kdos update install gaming`).

## Flags

- `-Dwith-sd-bus-provider=basu` — talk to the session bus through [basu](#port-basu), the one
  sd-bus library on KDOS. Upstream offers `systemd`, `elogind` and `no-daemon`;
  `basu-provider.patch` adds this choice.
- `-Dwith-privileged-group=gamemode` — install the polkit actions for the four `pkexec` helpers
  (`cpugovctl`, `cpucorectl`, `procsysctl`, `gpuclockctl`). With an empty group upstream installs
  no actions at all, and `pkexec` would then answer every helper with polkit's own
  `org.freedesktop.policykit.exec`, a password prompt a game cannot show. The rules file the same
  option installs, which grants the helpers to members of a `gamemode` group, is removed by
  `build.sh`: KDOS has no such group, and its own `50-kdos.rules` answers for the helpers instead
  (see Notes).
- `-Dwith-pam-renicing=false` — install no `/etc/security/limits.d/10-gamemode.conf`. Its one line
  lets the privileged group renice to −10, which matters only with `renice=` set in
  `gamemode.ini`, and upstream's default is `renice=0`.
- `-Dwith-examples=false` — no `gamemode-simulate-game` test program.
- `-Dwith-util=true` — build the four helpers the daemon runs through `pkexec`.
- `--wrap-mode=nofallback` — link the [inih](#port-inih) port rather than the copy under
  `subprojects/`.

## Notes

The governor, core and split-lock helpers default to no for everyone. `50-kdos.rules` grants them
to `wheel` at the machine, as [the security model](../../../../docs/kdos/03-architecture/security-model.md#what-50-kdosrules-changes)
lists; the GPU clock helper, which writes overclocking values, stays refused. `gamemoded` runs
`pkexec` as the user, so whether the grant reaches it depends on polkit seeing the daemon in the
user's active session.
