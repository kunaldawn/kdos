## About

[GameMode]{.idx} asks the system for more performance while a game runs, and gives it back when the
game ends. A game asks in one of two ways: it is linked against `libgamemode`, or you start it as
`gamemoderun <game>`. Either way the game registers with `gamemoded`, a per-user daemon (a
background program) on the session bus, the message bus that the programs of one login talk over.

For a registered game, `gamemoded` does the following, and undoes each afterwards:

- it switches the CPU governor, the kernel's policy for choosing the processor's speed, to
  `performance`;
- it raises the game's I/O priority;
- it turns off the kernel's split-lock mitigation;
- it keeps the screen from blanking.

`gamemoded -s` prints whether it is active, and `gamemodelist` lists the processes that asked for
it. The session bus starts the daemon on the first request, through
`com.feralinteractive.GameMode.service`. GameMode is in the `gaming` group, a set of ports that
`kdos update install gaming` installs together.

## Flags

- `-Dwith-sd-bus-provider=basu` — chooses the library the daemon talks to the session bus through.
  KDOS names [basu](#port-basu), its one sd-bus library. Upstream offers `systemd`, `elogind` and
  `no-daemon`; `basu-provider.patch` adds this choice.
- `-Dwith-privileged-group=gamemode` — installs the polkit actions for the four `pkexec` helpers
  (`cpugovctl`, `cpucorectl`, `procsysctl`, `gpuclockctl`). polkit is the service that decides
  whether a program may do something that needs root, and `pkexec` runs a command as root when
  polkit allows it. With an empty group upstream installs no actions at all. `pkexec` would then
  answer every helper with polkit's own `org.freedesktop.policykit.exec`, which is a password
  prompt, and a game cannot show one. The same option also installs a rules file that grants the
  helpers to members of a `gamemode` group. `build.sh` removes that file: KDOS has no such group,
  and its own `50-kdos.rules` answers for the helpers instead (see Notes).
- `-Dwith-pam-renicing=false` — installs no `/etc/security/limits.d/10-gamemode.conf`. That file
  has one line, which lets the privileged group renice (change a process's scheduling priority) to
  −10. It matters only with `renice=` set in `gamemode.ini`, and upstream's default is `renice=0`.
- `-Dwith-examples=false` — builds no `gamemode-simulate-game` test program.
- `-Dwith-util=true` — builds the four helpers the daemon runs through `pkexec`.
- `--wrap-mode=nofallback` — stops Meson from falling back to a bundled copy of a dependency, so
  the build links the [inih](#port-inih) port rather than the copy under `subprojects/`.

## Notes

polkit's default answer for the governor, core and split-lock helpers is no, for everyone.
`50-kdos.rules` grants them to members of `wheel`, the administrators' group, at the machine, as
[the security model](../../../../docs/kdos/03-architecture/security-model.md#what-50-kdosrules-changes)
lists. "At the machine" means a local session that is the active one, not an SSH login or a session
switched away from. The GPU clock helper writes overclocking values, so it stays refused.

`gamemoded` runs `pkexec` as the user. Whether the grant reaches it therefore depends on polkit
seeing the daemon in the user's active session.
