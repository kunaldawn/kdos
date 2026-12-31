# The daemons

A daemon is a program that runs in the background and waits for other programs to ask it for
something. A root daemon runs as root, the administrator account, so it can do things an ordinary
user's programs cannot. Your desktop runs as you, not as root, so when it needs one of those
things done it asks a daemon.

KDOS keeps six root daemons of its own. Each answers a few fixed questions. Between them they:

- open a named service in the firewall;
- say which application is spending the battery;
- kill a runaway program before the desktop freezes;
- mount application packs;
- set the machine's name, clock and keyboard;
- install a system update into the other [root slot](../06-reference/glossary.md#root-slot).

A program reaches a daemon in one of two ways, and some daemons offer both. The first is a Unix
socket in `/run`: a special file that two programs on the same machine use to talk to each other.
The second is the system bus, the machine-wide D-Bus message service, where a daemon takes a name
and other programs call it by that name.

Everything else a desktop asks of root, such as suspending, logging in or mounting a USB stick,
belongs to programs KDOS ports from upstream: elogind, polkit, udisks2 and the rest.

This chapter describes:

- KDOS's six root daemons;
- `kdos-mdnsd`, which answers `.local` names and binds its socket as root but then runs as
  `nobody`;
- the per-box Wayland socket `kdos-boxsock`, which sits close to privilege without being a root
  daemon;
- the other services that `ksvc`, the service supervisor, runs beside them;
- the two login-record services, `utmpd` and `wtmpd`.

It is written for two readers:

- **An administrator** who wants to know what each daemon allows, who may ask it, which file
  configures it and how to find out why something was refused. Read [At a glance](#at-a-glance)
  and [The shape they share](#the-shape-they-share), then the section for the daemon in question.
- **A contributor** changing a daemon or adding one. Read the whole chapter, then
  [Adding a root daemon](#adding-a-root-daemon).

Three other pages cover what this one leaves out:

- [The security model](../03-architecture/security-model.md) argues why the authorisation is
  shaped this way, and what it defends against.
- [Boot and init](../03-architecture/boot-and-init.md) explains how init starts services.
- [Filesystem and IPC](../06-reference/filesystem-and-ipc.md) lists every socket path, bus name
  and verb on the system.

## At a glance

This section is the quick reference: which daemons exist, how to start and stop one, and who is
allowed to ask each for what.

Each root daemon is one binary in `/usr/sbin`. A script in `/etc/init.d` starts it at boot, and
[`ksvc`](../06-reference/glossary.md#ksvc), the service supervisor in `kdos-tools`, keeps it
running.

D-Bus can start a program on demand when something calls its name, if the program ships an
activation file. None of these daemons ships one: a bus name is taken by the supervised daemon or
by nobody.

In the table, "Socket" and "System bus" are the two ways in, and the last column says when the
boot leaves the daemon out.

| Daemon | Socket | System bus | Command-line client | Other clients | Init script | Skipped at boot when |
|---|---|---|---|---|---|---|
| `kdos-settingsd` | — | `org.freedesktop.hostname1`, `org.freedesktop.timedate1`, `org.freedesktop.locale1`, `io.kdos.Dns1` | `kdos timezone`, `kdos hostname`, `kdos locale`, `kdos keymap` | System Settings' Date & Time and Encrypted DNS pages, plasma-setup, the login screen's KWin (`kwin_wayland --locale1`), startplasma, System Monitor's OS sensors | `43_settingsd.sh` | The binary is missing |
| `kdos-sysupdated` | — | `org.freedesktop.sysupdate1`, `io.kdos.Slots1` | `kdos update`, `kdos-bootctl` (which it runs) | Discover, the System Versions page, `kdos-notice` | `46_sysupdated.sh` | The binary is missing |
| `kdos-powerd` | `/run/kdos-powerd.sock` | `io.kdos.Power1` | `kdos-power` | The Firewall settings page, `kdos-fwask` and `kded-kdos` (over the bus), `kdos theme`, `kdos phosphor`, `kdos doctor` | `55_powerd.sh` | The binary is missing |
| `kdos-energyd` | `/run/kdos-energyd.sock` | — | `kdos-energy` | System Monitor's KDOS sensors (`ksystemstats-kdos`), `kdos doctor` | `56_energyd.sh` | The binary is missing, or no `/sys/class/powercap/*/energy_uj` is readable |
| `kdos-oomd` | `/run/kdos-oomd.sock` | — | — | `kdos doctor`, `kdos-notice` | `57_oomd.sh` | The binary is missing, or `/proc/pressure/memory` is not writable (the kernel has PSI off) |
| `kdos-packd` | `/run/kdos-packd.sock` | — | — | `kdos-appbox` (and `kdos app`, which runs it), Discover's KDOS backend, `kdos doctor` | `59_packd.sh` | The binary is missing, or `erofs` is absent from `/proc/filesystems` even after `modprobe erofs` |
| `kdos-mdnsd` | UDP `127.0.0.1:5380`, as `nobody` | — | — | NetworkManager's dnsmasq, for every `.local` lookup | `45_mdns.sh` | The binary or `avahi-daemon` is missing, or avahi is disabled |

`kdos-powerd` and `kdos-energyd` are each one binary with two names. Run under the daemon's name,
the binary serves the socket. Run under the client's name (`kdos-power`, `kdos-energy`), it sends
one request and prints the answer.

### Starting and stopping one by hand

You control a daemon with the `service` command, which is a second name for `ksvc`. It takes the
verb first and then the **service name**. The service name is the init script's name without its
two-digit prefix and `.sh` suffix, so `55_powerd.sh` is the service `powerd`:

```sh
service status powerd
service restart settingsd
service stop packd
service start energyd
service list                # every service, whether it starts at boot, and its state
service disable oomd        # do not start it at boot
```

A script started by `service` gets the environment boot gives it, whoever runs the command:
`HOME=/`, your `TERM` and the boot scripts' `PATH`, and nothing else from your shell. A daemon
started by hand therefore behaves as it does at boot. Without that, a root login shell's
`XDG_CACHE_HOME=/root/.cache` would reach a daemon a script runs as another account, which then
cannot open it (`llama-server` running as `nobody` fails to start that way). The scripts that drop
to another account (`86_kiwix-serve.sh`, `87_kolibri.sh`, `88_llama-server.sh`) also pass
`setpriv --reset-env`, which gives the daemon that account's own `HOME`, `USER` and `SHELL`. `service
--user` is the exception: a user's services are the session's, and keep its environment.

`rcS` and `rcK` are the boot and shutdown scripts in `/etc/init.d`. They run every numbered
service script in order (see [Boot and init](../03-architecture/boot-and-init.md)). `disable`
creates a marker file, `/etc/service.disabled/<name>`, and both scripts skip a service that has
one. `enable` removes the marker.

You can shorten a name. A name that matches no script exactly is matched as a substring, so
`service status pack` also reaches `59_packd.sh`. The daemon's full name (`kdos-powerd`) matches
nothing, because it contains the service name rather than the other way round.

The shortened form works for `status`, `start`, `stop` and `restart` only. Give `enable` and
`disable` the exact service name. They check that some script matches, then write or remove the
marker under the name exactly as you typed it, while `rcS` and `rcK` look for the marker under the
script's own service name. So `service disable pack` reports success, creates
`/etc/service.disabled/pack`, and disables nothing.

### Who may ask for what

A daemon that acts as root has to decide whose requests it will carry out. Two kinds of gate stand
in front of these daemons, one for each way in:

- **A socket** asks the kernel who the caller is. It admits root and the `wheel` group, which is
  the group of administrators.
- **A bus method** asks polkit about the caller. polkit is the service that decides whether a
  caller may do a privileged action, sometimes after asking for a password. Its answer follows
  the action's defaults and whatever `/etc/polkit-1/rules.d` says.

The table also has a column for "the active local session". That is the person at the machine,
as [elogind](../06-reference/glossary.md#elogind) reports it.

| Daemon | root | `wheel` | The active local session | Anyone else |
|---|---|---|---|---|
| `kdos-settingsd` | Every method, without asking polkit | polkit's answer | Time zone and network time without a password (the Date & Time page asks for one anyway, see [Checking, then asking, then writing](#checking-then-asking-then-writing)); the clock, locale, keyboard, names and encrypted DNS after an administrator's password | Refused |
| `kdos-sysupdated` | Every method, without asking polkit | polkit's answer | Checking and `Bless` without a password; installing, trying a slot and changing the channel after an administrator's password | Refused |
| `kdos-powerd`, socket | Every verb | Every verb | `ping`, `firewall list`, `firewall knocks`, and `accent` and `splash` when polkit grants them without a prompt | `ping`, `firewall list` and `firewall knocks` |
| `kdos-powerd`, bus | Every method | polkit's answer | The accent and the splash without a password; the firewall after an administrator's password | The reads only |
| `kdos-energyd` | Every verb | Every verb | Refused | Refused |
| `kdos-oomd` | Every verb | Every verb | Every verb | Refused |
| `kdos-packd` | Every verb | Every verb | Refused | Refused |

The non-administrator column of a socket is never a group. `kdos-oomd` asks elogind whether the
caller's user has the active session on a seat (a seat is one set of screen, keyboard and mouse
that a person sits at), and `kdos-powerd` asks polkit. `kdos-oomd`'s question is about the user,
not the caller's own session: while you are active at the seat, any process of yours is answered,
your ssh login or an `su - <you>` shell included. A user with no active session at a seat, such as
one logged in only over ssh, gets the administrators' answer or nothing.

To find out which row a user falls in, run the daemon with `--explain <user>`. Each daemon has
that flag.

## The shape they share

Every root daemon here is built the same way. Knowing the pattern once tells you how to run,
diagnose and review all six. The four parts below cover how a daemon is kept running and where it
logs, how its socket decides who is calling, how a request travels, and how a daemon is tested
without root.

### Supervision and logging

Supervision means that another program, the supervisor, starts the daemon, watches it and starts
it again if it exits. This part tells you what happens when you start or stop a service and where
to read what a daemon printed.

**Starting.** A daemon runs in the foreground and never forks into the background. The init script
calls `supervise <name> <binary>` from `/etc/init.d/service_helper`. The supervisor then:

- leads its own process group, which is a set of processes that can be signalled together;
- writes `/run/kdos-svc.<full name>.pid`;
- restarts the daemon five seconds after it exits.

**Stopping.** `service stop <name>` sends SIGTERM, the signal that asks a program to exit, to the
whole group. It waits for the group to empty, checking every 50 ms. When the stop grace runs out
it sends SIGKILL, the signal a program cannot refuse, to whatever is left. The grace is five
seconds unless the init script passed `supervise --stop-grace <seconds>`; none of these six
daemons does.

**Edge cases.** Three cases are handled so that a running daemon can always be found and stopped:

- `supervise` on a name whose supervisor is alive starts nothing and says `[SKIP]`, so a second
  `service start` cannot leave a daemon nothing stops.
- A `SIGTERM` sent to the supervisor alone is passed on to its group, so the daemon goes with it.
- A daemon whose supervisor was killed outright is still found through the state file. `service
  status` reports it as `[FAIL]` rather than `[DOWN]`, `service start` refuses to start a second
  beside it, and `service stop` ends it.

**Where the output goes.** The daemon's output goes to syslog, the system log, and to a small file
in `/run`. The supervisor points the daemon's standard output and error, and its own *Starting*
and *Exited* lines, at a forwarder process. The forwarder does two things with each line:

- It sends the line to syslog as a daemon-facility message tagged with the daemon's full name. A
  facility is syslog's label for the kind of program a message came from.
  (`supervise --facility <name>` picks another facility; none of these six daemons uses it.)
- It appends the line to `/run/kdos-svc.<full name>.log`: for example
  `/run/kdos-svc.kdos-powerd.log`, tagged `kdos-powerd`.

Files and tags use the full name; only the `service` command takes the short one. The file holds
at most 64 KiB. When it would grow past that it is renamed to `/run/kdos-svc.<full name>.log.old`
and a fresh one starts. The file is what you read before `syslogd` is up or while it restarts.

**Why a forwarder.** The daemon never keeps the file descriptors (open files) it inherited. Under
`rcS` those point at the boot step's capture file on the `/run` tmpfs, a filesystem held in
memory. Keeping them would cause two problems: a daemon that crash-looped would fill memory until
the next reboot, and a daemon that logs only to standard error would never reach
`/var/log/messages`.

The forwarder ignores the SIGTERM that `service stop` sends the group, and exits only when the
daemon's end of the pipe closes. So what a daemon prints while shutting down is kept, and the
daemon never writes into a pipe with no reader.

**Skipping at boot.** The init script checks the machine first and skips with a reason. A daemon
that cannot do its job on this machine (no energy counter, no
[PSI](../06-reference/glossary.md#psi), no [EROFS](../06-reference/glossary.md#erofs)) is skipped
and prints
`[SKIP] <name>: <reason>` at boot. The check is in the script because a daemon that refuses to
start under a respawn loop is restarted every five seconds for as long as the machine is up.

The script cannot see every refusal. One example is `kdos-energyd` finding no usable energy domain
after the script's glob (its file-name pattern) matched. Such a daemon is restarted every five
seconds, and `service status` reports it as `[FAIL]` with its exit status rather than `[ OK ]` (see
[ksvc and service](kdos-command.md#ksvc-and-service)).

**Daemons on the bus.** The two bus-only daemons use two more `supervise` options:

- `--restart-with dbus` ties the daemon to the system bus's own service. Both daemons exit when
  their connection to the bus goes, and the supervisor starts each again five seconds later, as
  after any exit. The option holds that start while the bus is between two runs, so the daemon
  takes its names on the new bus. It also ends a daemon that is still running after the bus's
  service was restarted or stopped.
- `--final-exit 3` stops the respawn when the daemon exits 3, which `kdos-settingsd` and
  `kdos-sysupdated` do when another process already owns one of their names. Restarting cannot
  change that.

An init script whose daemon owns a bus name calls `wait_bus_name <name>` after `supervise`. That
call holds the boot for up to ten seconds until the name has an owner, so the scripts after it
find the name taken. `kdos-powerd`'s script waits for `io.kdos.Power1` only when a system bus is
running: its socket answers whether or not the bus is up, and it retries the bus itself.

### The socket and the identity check

This part explains how a socket daemon knows who is asking, and why the socket file's permissions
are not what protects it.

The four daemons with a socket each own one in `/run`, named after the daemon. Each removes a
stale one before binding, so that a socket file left by a crash cannot hold the name.

**Anyone may connect; identity decides.** The socket is mode 0666, which lets every user connect.
The real check is the caller's identity. The daemon asks the kernel for the connecting process's
credentials (`SO_PEERCRED`, which the caller cannot forge) and answers `err not permitted` to
anyone it does not admit. The file mode is left open on purpose: a mode that looked like the
authorisation is a mode somebody eventually loosens.

**One group check for every daemon.** There is one implementation of the group check,
`kb_uid_allowed()` in `libkbase`. It works like this:

1. It admits uid 0, which is root, outright.
2. Otherwise it looks the uid up in the password database and reads `/etc/group`.
3. It admits the account when the id of the group being checked (`wheel` for these sockets) is
   the account's primary group, or the account's name is in that group's member list.

Membership is therefore read at the moment of the request, not from the caller's process
credentials, and a group change applies to the next request without a new login.

No daemon keeps its own copy of the rule: a copy per daemon is a rule that gets tightened on one
socket and stays loose on the others. A daemon that admits more than root and `wheel` states the
difference beside its own call, as `kdos-oomd` and `kdos-powerd` do.

**The client never names a path.** Every verb takes an identifier from a list the daemon itself
published: a firewall service name, an accent, a pack id.

**Connections are not passed on.** The listening socket and every accepted connection are
close-on-exec (`SOCK_CLOEXEC` on the `socket()` and on `accept4()`). Close-on-exec means the
kernel closes the connection in any program the daemon starts, so no program a daemon runs
inherits a client's connection. A program that kept one open would hold it past the reply. For
example, `kdos-powerd`'s `firewall ssh on` starts `sshd` under its supervisor, and a client whose
connection a running program still holds never reads the end of its answer.

### One request per connection

The protocol on a socket is short. The client connects, writes one short line, reads the answer
and the connection closes. There is no session state.

Each daemon serves one request at a time. `kdos-powerd`, `kdos-energyd` and `kdos-oomd` give a
connection two seconds to send its request. The limit is there because the same loop drives
`kdos-powerd`'s bus face, `kdos-energyd`'s sampler and `kdos-oomd`'s pressure trigger, and a
client that connected and said nothing would otherwise stop them. `kdos-packd` sets no such limit,
so a connection that never speaks delays every later request until it closes.

The two bus daemons never block on polkit. An interactive check lasts as long as somebody takes to
type a password. So the question goes out asynchronously and the method call is answered when
polkit is; the bus keeps answering other callers meanwhile.

### Fixtures, skips and test sockets

This part is for contributors. It describes how each daemon can be tested without root and
without putting a real machine at risk.

**Fixture mode.** `kdos-energyd`, `kdos-oomd` and `kdos-packd` each have a
[fixture](../06-reference/glossary.md#fixture) mode: the daemon can be pointed at a recorded copy
of the system state and made to print what it would do without doing it. This is how the selection
logic, which decides what gets measured, mounted or killed, is tested without a machine to lose.

The other three are tested differently, and each is described in its own section:

- `kdos-powerd` has no fixture mode. Its `--explain`, `--firewall`, `--accent`, `--splash` and
  `--file-sharing` flags run the same rules against a scratch `/etc` instead (see
  [Diagnosis and testing](#diagnosis-and-testing)).
- `kdos-settingsd` reads a scratch tree from environment variables.
- `kdos-sysupdated` serves a test bus over a fixture root.

**Test sockets.** Each socket daemon reads another socket path from an environment variable
(`KDOS_POWERD_SOCKET`, `KDOS_ENERGYD_SOCKET`, `KDOS_OOMD_SOCKET`, `KDOS_PACKD_SOCKET`) so the test
suite can run it unprivileged. Moving the socket grants nothing: the check is the caller's
identity, never the path.

`kdos-powerd`, `kdos-oomd` and `kdos-packd` refuse to start on their real socket unless they are
root, because an unprivileged daemon would answer `ok` to work it cannot do. `kdos-energyd` has no
such check; it refuses to start when it cannot read the energy counter, which without root it
cannot.

**Long socket paths.** A socket address holds at most 107 bytes of path. `kdos-packd` refuses to
start on a longer path, because truncating would bind a socket at a path nobody asked for, and the
next start would fail with "address already in use" for a file that appears not to exist.
`kdos-powerd`, `kdos-energyd` and `kdos-oomd` cut an over-long path to fit and bind at the
shortened one.

## kdos-powerd

`kdos-powerd` changes the few root-owned settings that a desktop running as an ordinary user still
needs to change:

- which named services the firewall lets in;
- the [accent](../06-reference/glossary.md#accent), the colour scheme that everything drawn before
  a login wears (the boot menu, the splash, the text console and the login screen);
- the splash's motion.

It offers the same verbs twice: a socket for the `kdos` command, and `io.kdos.Power1` on the
system bus for System Settings. The bus face alone also starts Samba once an account can share
folders; see [Starting Samba for a shared folder](#starting-samba-for-a-shared-folder).

Suspend, power-off and reboot are not this daemon's. They belong to elogind, which Plasma's Leave
menu, PowerDevil and the lid switch all reach through `org.freedesktop.login1`; see
[What happens around a suspend](#what-happens-around-a-suspend).

These are the verbs the socket accepts, and who may send each:

| Verb | Who, over the socket | Does |
|---|---|---|
| `ping` | Anyone | Answers `ok` |
| `firewall list` | Anyone | One row per named service: name, `on` or `off`, and what the service is for (the For column below, in the daemon's words), tab-separated, then `ok` |
| `firewall knocks` | Anyone | One row per named service: name and the number of packets turned away while it was closed, or `-1` where nothing was counted, then `ok` |
| `firewall <service> on\|off` | root, `wheel`, or polkit's `io.kdos.firewall.set` without a prompt | Open or close one named service |
| `accent <scheme>` | root, `wheel`, or polkit's `io.kdos.accent.set` without a prompt | Recolour the boot menu, the splash, the text console and the login screen |
| `splash phosphor\|snow\|modern` | The same as `accent` | Choose the boot splash's motion |

The three reads answer anybody. They give out a liveness check, a file every user can read, and
counts of packets that were dropped.

Every refusal is written to the daemon's log with the caller's uid and the action polkit did not
grant, so a setting that did not change can be attributed.

### The client

`kdos-power` is the command-line client. It sends one request to the daemon's socket and prints
the answer:

```sh
kdos-power suspend|poweroff|reboot
kdos-power ping
kdos-power firewall list|knocks|<service> on|off
kdos-power accent <scheme>
kdos-power splash phosphor|snow|modern
```

`suspend`, `poweroff` and `reboot` never reach the daemon. The client replaces itself with
`loginctl suspend`, `loginctl poweroff` or `loginctl reboot`, run as the caller. This is the same
path the Leave menu takes, and it has three effects:

- elogind sees the caller;
- polkit answers about the caller's session;
- the screen locker's sleep inhibitor gets its lock in before the machine goes down.

When `loginctl` cannot be run the client says that elogind owns these and exits 1.

Every other verb is one request line of at most 63 bytes, newline included; the daemon reads
nothing past that.

The exit status tells a script what happened:

| Exit status | Means |
|---|---|
| 0 | The daemon answered `ok` |
| 1 | The daemon answered `err …`, closed without answering, or is not running (``kdos-power: no kdos-powerd — `service start powerd` ``) |
| 2 | Bad usage, or an argument too long for the request line |

When the daemon is not running, start it with the command the client prints, `service start
powerd` (see [Starting and stopping one by hand](#starting-and-stopping-one-by-hand)).

Where the reply is printed depends on the verb:

- `firewall` prints the daemon's whole reply on standard output, the `err` line included, so a
  caller capturing the table reads all of it.
- For `accent` and `splash` an error is printed to standard error as `kdos-power: <reply>`. A
  success that left something unchanged prints the daemon's note the same way, such as
  `kdos-power: (boot menu unchanged)`.

### io.kdos.Power1

`io.kdos.Power1` is the daemon's face on the system bus. It lives at `/io/kdos/Power1` on
interface `io.kdos.Power1`, and it is what the Firewall settings page and `kdos-fwask` call. Root
owns the name; anybody may call it, and polkit decides who may change anything.

The first table lists what the interface offers. A method is something a caller asks the daemon to
do, a property is a value a caller can read, and a signal is a notice the daemon sends out.

| Member | Kind | Does |
|---|---|---|
| `ListFirewallServices() → a(sbs)` | Method | Each named service: name, whether it is open, what it is for |
| `ListFirewallKnocks() → a(st)` | Method | Each closed service and the packets turned away |
| `SetFirewallService(s name, b open)` | Method | polkit `io.kdos.firewall.set` |
| `SetAccent(s scheme)` | Method | polkit `io.kdos.accent.set` |
| `SetSplash(s motion)` | Method | polkit `io.kdos.accent.set` |
| `StartFileSharing()` | Method | polkit `io.kdos.filesharing.start`; runs `/etc/init.d/83_samba.sh start` |
| `Accent` (`s`) | Property, emits change | The scheme `/etc/kdos/accent` names |
| `Accents` (`as`) | Property, constant | Every scheme this build knows |
| `FirewallServicesChanged()` | Signal | After any firewall change, from either face |

The second table is the shipped polkit policy for the three actions. `yes` allows the call without
a password, `no` refuses it, and `auth_admin_keep` asks for an administrator's password and
remembers the answer for a short time.

| Action | Active local session | Inactive | Any other |
|---|---|---|---|
| `io.kdos.firewall.set` | `auth_admin_keep` | `no` | `no` |
| `io.kdos.accent.set` | `yes` | `no` | `no` |
| `io.kdos.filesharing.start` | `yes` | `no` | `no` |

polkit is asked about the caller's bus name, which polkitd resolves to a process and a session
itself. Nothing the caller says about who it is takes part.

A caller that did not allow a prompt is not prompted: a challenge it could have answered comes
back as the standard `InteractiveAuthorizationRequired` error rather than `AccessDenied`. A bad
name answers `io.kdos.Power1.Error.NoSuchService`, `NoSuchAccent` or `NoSuchMotion`.

The socket comes up before the bus and does not wait for it. A system bus that cannot be reached is
retried every five seconds from the daemon's loop while the socket answers, so the `kdos` command
reaches the firewall on a machine whose bus is down.

### Starting Samba for a shared folder

Samba is the software that shares folders with Windows and other computers, and `smbd` is its
server program. This section explains when `smbd` starts, and why a folder you share from the file
manager works without a reboot.

**At boot.** `smbd` does not run until some account can share. Samba's service script
`/etc/init.d/83_samba.sh` makes `/var/lib/samba/usershares` (root's, group `sambashare`, mode
1770). It starts `smbd` only when one of these is true:

- the `sambashare` group has a member in `/etc/group`;
- that directory holds a usershare, which is a share that an ordinary user defined;
- `/etc/samba/smb.conf` defines a share below `[global]`.

Otherwise it prints `[SKIP] samba: no account shares folders`.

**Why `smbd` must be up first.** `smbd` has to be running before the first share can be made. A
folder shared from Dolphin's Share tab is a file `net usershare add` writes into the directory as
the user. Before it writes, `net` turns every name in the share's ACL (its access list), Dolphin's
`Everyone` among them, into a SID by asking the local `smbd`. A SID is a security identifier, the
id that Windows file sharing uses for a user or group. With `smbd` down, `net` fails with "cannot
convert name … to a SID" and writes nothing.

**Starting it in a session.** The Share tab adds its user to `sambashare`. The membership counts
from that user's next login, and that login can come before the next boot. So the session's
`kded-kdos` module calls `StartFileSharing()` once when it loads in a session whose credentials
can write into the usershare directory, which only a member's can.

The method takes no argument, so a caller names nothing. After polkit's
`io.kdos.filesharing.start`, which the person at the machine is granted, the daemon runs
`/etc/init.d/83_samba.sh start` as an argument vector (the program and its arguments as a list,
with no shell in between), and the script decides again. That is all the next boot would do, which
is why the action needs no password.

A few details follow from this:

- The call is refused with `io.kdos.Power1.Error.Failed` while `/etc/service.disabled/samba`
  exists, the boot's own marker for a service an administrator turned off, or when Samba is not
  installed.
- A service already supervised is not started twice, so the call at every later login costs one
  script run.
- Nothing stops `smbd` again. Leaving the group or removing the last share leaves it serving
  nothing until the next boot, which then does not start it.

**The lock directory.** Samba's lock directory is `/var/lib/samba/lock`, which the package
carries, root's and mode 0755. `smbd` refuses to start when the `msg.lock` directory inside it
belongs to anybody but root. Any Samba client run first, `net usershare` among them, makes the
lock directory as the user when it can. In a directory only root can write to, a client makes
nothing and still works.

### What happens around a suspend

Suspending puts the machine to sleep with its state kept in memory. elogind runs a suspend; this
daemon takes no part in it. What runs, in order:

1. Whatever asked (`kdos-power suspend`, the Leave menu, PowerDevil, or the lid, which
   `/etc/elogind/logind.conf.d/50-kdos.conf` sets to suspend unless the machine is docked) calls
   login1's `Suspend`, and polkit answers for the caller's session.
2. elogind emits `PrepareForSleep(true)` and waits up to five seconds (`InhibitDelayMaxSec=5`) for
   the delay inhibitors to let go. A delay inhibitor is a hold that a program takes with elogind to
   finish something before the machine sleeps. kscreenlocker locks the session there, and
   NetworkManager, built with `-Dsuspend_resume=elogind`, takes its devices down.
3. The hooks in `/usr/lib/elogind/system-sleep` run, TLP's `49-tlp-sleep` among them, which saves
   the radio states and applies TLP's suspend settings.
4. The kernel suspends to RAM. The hybrid modes are off in
   `/etc/elogind/sleep.conf.d/50-kdos.conf`. Hibernation goes through the same steps with login1's
   `Hibernate`, and a hook of its own, `90-kdos-hibernate`; see
   [Hibernation](../03-architecture/boot-and-init.md#hibernation).
5. On waking the hooks run again with `post`, and `PrepareForSleep(false)` brings NetworkManager
   back.

A press of the power key shuts down wherever it lands. At the login screen and on a console
elogind acts on it (`HandlePowerKey=poweroff`), which is init's ordinary shutdown through `rcK`
(see [Boot and init](../03-architecture/boot-and-init.md#shutdown)). Inside a Plasma session,
the lock screen included, PowerDevil holds the key's inhibitor and acts instead: KDOS sets its
**When power button pressed** to Shut down (`PowerButtonAction=8` in
`/usr/share/kdos/xdg/powerdevilrc`), which logs out through ksmserver as the Start menu's Shut
Down does and then calls login1's `PowerOff`. KWin asks every window to close, and an
application with unsaved work asks to save it. After 10 seconds KWin's notification offers Cancel
Logout; after 2 minutes KWin logs out anyway and the unsaved work is lost. The application's own
Cancel does not stop it; only Cancel Logout, or closing the notification, does. Plasma's own
default, the logout screen, waits for a choice with no countdown and is not shown over a locked
screen, so a press from a hypervisor or an absent user would power nothing off.

### accent

`accent <scheme>` recolours what the machine draws before anyone has logged in. It takes one of
the eight scheme names compiled into `libkcolor`: `phosphor`, `amber`, `ice`, `bone`, `norton`,
`borland`, `perfect` or `paper`. The name is matched by `kcol_find()`; anything else is refused
with `err not an accent`. There is no path to aim and nothing to traverse, which is why this verb
is safe to reach from a session.

It writes only root-owned files and the login screen's own. There are three parts.

**The accent file.** `/etc/kdos/accent` holds the scheme's name. `rcS` reads it to recolour the
boot splash that is already running, and the bus face's `Accent` property reports it.

**The boot menu and the text console.** The boot menu is `limine.conf` on the EFI system
partition (the [ESP](../06-reference/glossary.md#esp)), and the text-console palette is
`/etc/vtrgb`. The daemon changes both by running `kdos-bootctl theme <scheme>`, which owns both
files. `kdos-bootctl` is found through the daemon's inherited `PATH`; every other program the
daemon runs is named by absolute path.

**The login screen.** The login screen is drawn by the [SDDM](../06-reference/glossary.md#sddm)
[greeter](../06-reference/glossary.md#greeter). The greeter runs as the `sddm` account and takes
its look from that account's `~/.config/kdeglobals`, `plasmarc` and `kcminputrc` and the picture
`~/kdos-background.png`.

- One set per accent is built into `/usr/share/kdos/greeter/<accent>/`. A light accent's set
  carries its dark partner, because the greeter never follows day and night.
- The daemon copies the accent's set into the `sddm` home.
- While the snow splash is chosen (see [splash](#splash)) the picture copied is the set's
  `winter.png`, the accent's winter picture from kdos-addons dimmed like the rest, in place of
  `background.png`; a set without one keeps `background.png`.
- The `sddm` home, which must be under `/var/lib`, is made when it is missing and given to the
  account, mode `0750`. The owner and mode are set through the directory the daemon opened, and the
  open follows no link, so a link at that path is left as it is.
- The copy runs in a child with the `sddm` account's uid and gid and no other group, so a link the
  account left in place of a file is never followed as root.
- A set missing a file leaves the greeter as it was, and each file is replaced by a rename.

The verb recolours nothing inside a session. That is `kdos theme`'s job, which runs as the user
and touches only the user's own files; `kdos theme` calls this verb for the parts that need root.

A machine with no writable ESP, or no greeter, is not a failure. The live medium is read-only, and
a machine may have no `/boot/efi` at all. When a part cannot be written the verb still succeeds and
names what stayed as it was: `ok <scheme> (boot menu unchanged)`, `(login screen unchanged)` or
`(boot menu and login screen unchanged)`. Refusing would make `kdos theme` look broken on the ISO,
where everything else recolours correctly.

### splash

The [splash](../06-reference/glossary.md#splash) is the animation shown while the machine boots.
`splash phosphor|snow|modern` sets its motion:

- `phosphor`: a CRT power-on with Phosphor mode;
- `modern`: a flat mark without it;
- `snow`: the flat mark with snow falling behind it for the holiday look.

The splash runs in the [initramfs](../06-reference/glossary.md#initramfs) before any root
filesystem is mounted, so the kernel command line is the one thing it can read. The verb therefore
runs `kdos-bootctl splash <motion>`, which writes `kdos.splash=<motion>` on every KDOS entry in
`limine.conf` (nothing for `modern`).

Any other word is refused with `err not a splash motion (phosphor, snow or modern)`. On a machine
whose boot menu cannot be written the answer is `ok <motion> (boot menu unchanged)`, for the
accent's reason. `kdos phosphor on` and `off` send it, and so do `kdos season on --splash` and its
`off`.

`snow` is the whole holiday look before a login, the boot and the login screen as one machine
choice:

- The verb keeps `/etc/kdos/season` while the motion is `snow` and removes it for any other.
- Whenever that file is made or removed it copies the login screen again, the winter picture while
  the file is there (see [accent](#accent)). An accent switch while it is there keeps the winter
  picture.
- The answer then also names a login screen that could not be written, as `accent`'s does.
- A machine that never chose snow is never touched by this step.

A slot of an earlier release, whose splash does not know the word, draws Modern for it. The word
is one Limine passes on untouched, so a boot menu of an older Limine reads it like any other.

### firewall

A firewall decides which network connections from other machines are let in. The `firewall` verb
opens or closes one service at a time.

`firewall` names services, never ports, and the table of what each name means belongs to the
daemon. A port is the number a network program listens on. A client that could name a port could
open any port; a client that can only name `ssh` opens exactly what the daemon's table says `ssh`
is. The Firewall settings page asks for the list rather than carrying its own copy.

In the table below, the For column is the sentence the Firewall page shows under each name and
`firewall list` prints. The Served by column names the service script or program behind it, which
the page does not show.

| Service | Opens | For | Served by |
|---|---|---|---|
| `ssh` | TCP 22 | Logging in to this computer over SSH | `70_sshd.sh`. Turning it on also removes `/etc/service.disabled/sshd` and starts `sshd`; turning it off puts the marker back and stops `sshd` |
| `http` | TCP 80 | A web server on this computer | Any |
| `https` | TCP 443 | A web server on this computer, over HTTPS | Any |
| `ipp` | TCP 631 | Sharing a printer with other computers | CUPS |
| `smb` | TCP 445 | Sharing files with Windows and other computers (SMB) | `83_samba.sh` |
| `kiwix` | TCP 8080 | Offline content served by Kiwix | `kiwix-serve`, on its default port |
| `mqtt` | TCP 1883, 8883 | An MQTT broker for devices on the network (Mosquitto) | `73_mosquitto.sh` |
| `xmpp` | TCP 5222 | A chat server for XMPP clients (Prosody) | `74_prosody.sh` |
| `nfs` | TCP 2049 | Sharing files with other computers over NFS | `72_nfsd.sh` (NFSv4) |
| `babel` | UDP 6696 | Mesh routing with Babel | `31_babeld.sh` |
| `nut` | TCP 3493 | Telling other computers how the UPS is doing (NUT) | `56_nut.sh` |
| `snmp` | UDP 161 | Answering SNMP queries about this computer | `71_snmpd.sh` |
| `mumble` | TCP 64738, UDP 64738 | A Mumble voice chat server | `75_mumble-server.sh` |
| `caldav` | TCP 5232 | Shared calendars and contacts (Radicale) | `77_radicale.sh` |
| `mail` | TCP 25, 143, 465, 587, 993 | A mail server for the network (Maddy) | `78_maddy.sh` |
| `irc` | TCP 6667, 6697 | An IRC chat server | `79_ngircd.sh` |
| `dlna` | TCP 8200, UDP 1900 | Sharing media with TVs and players (DLNA) | `84_minidlna.sh` |
| `tryton` | TCP 8000 | GNU Health for Tryton clients | `85_gnuhealth.sh` |
| `caddy` | TCP 8443 | The Caddy web server's HTTPS site | Caddy, the listener of the shipped `/etc/caddy/Caddyfile` |
| `mosh` | UDP 60000–61000 | Mosh sessions to this computer (needs SSH too) | `mosh-server`, after an SSH login, so `ssh` must be on as well |
| `syncthing` | TCP 22000, UDP 22000, UDP 21027 | Syncing folders with Syncthing | Syncthing: sync, and local discovery |
| `kdeconnect` | TCP 1714–1764, UDP 1714–1764 | KDE Connect with a phone on the network | `kdeconnectd` in a session |
| `vnc` | TCP 5900 | Sharing this desktop over VNC (Krfb) | krfb, on its default port, while sharing is on in a session |
| `rdp` | TCP 3389 | Sharing this desktop over RDP (KRdp) | krdp, on its default port, while sharing is on in a session |
| `xonotic` | UDP 26000 | Hosting a Xonotic game for the network | A Xonotic server |

A port moved in krfb's or krdp's own settings stays shut until a hand-written rule beside the
daemon's file opens it.

**A closed service is counted.** The daemon counts the packets turned away from each closed
service, which is called a knock here. In the daemon's file an open service is its rule. A closed
one is the same match, for a packet from another machine (`fib saddr type != local`), counting
into a named counter, `kdos_knock_<service>`, after which the packets meet the chain's policy and
are dropped.

A packet this machine sent itself is not counted. Its own broadcasts (KDE Connect's identity
packet, Syncthing's discovery, SSDP) loop back in on the network interface, and counted they would
be a knock with nobody knocking.

`firewall knocks` and `ListFirewallKnocks` read those counters with `nft list counters`. That is
how the Firewall page and `kdos-fwask` can say that a phone or an RDP client was turned away and
offer to let it in by name.

A reload rebuilds the table, so every change starts every counter from zero. A counter the kernel
does not hold reads `-1`, which is not the same as nothing having knocked.

**How a change is applied.** The rules are written for nftables, the kernel's firewall, whose
command is `nft`. A toggle takes four steps:

1. The daemon reads which names are on by looking for each rule's exact text in
   `/etc/nftables.d/50-kdos-services.nft`.
2. It rewrites that file **whole** from the names that are on, as additions to the `input` chain of
   the `inet filter` table. It never merges, because merging means parsing nftables syntax, and a
   parser that got it wrong would leave a port open that the settings page showed as closed.
   Anything you write by hand belongs in another file under `/etc/nftables.d`, which the daemon
   never reads or touches. The new file is renamed into place before anything checks it, because
   the check reads it through `/etc/nftables.conf`'s include. The daemon reads the current file
   first so that it can put it back; a file that exists but cannot be read refuses the toggle with
   `err cannot read the current rules`.
3. It runs `nft --check -f /etc/nftables.conf`. If the ruleset would not load, the previous
   `50-kdos-services.nft` is put back, or removed if there was none, and the answer is
   `err the ruleset would not load; nothing changed`. The kernel keeps the previous rules, and
   `firewall list` and the next boot see the previous state too.
4. It runs `nft -f /etc/nftables.conf`. That file deletes and rebuilds only its own `inet filter`
   table, so the NAT (address translation) that netavark, the container network backend, sets up for
   rootful containers and NetworkManager's for a hotspot survive a toggle. If the load itself fails,
   the previous file is put back the same way and the answer is `err the ruleset did not apply`.

A successful toggle answers `ok <service> on|off` and emits `FirewallServicesChanged`. An unknown
name answers `err no service called that`; a state other than `on` or `off` answers
`err a service is on or off`.

### Diagnosis and testing

```sh
kdos-powerd --explain <user>
kdos-powerd --firewall list|knocks
kdos-powerd --firewall <service> <on|off>
kdos-powerd --accent <scheme>
kdos-powerd --splash phosphor|snow|modern
kdos-powerd --file-sharing
```

These flags run the daemon's binary without the socket. The first is for finding out why a request
was refused; the rest are for testing.

`--explain` answers "would this user be allowed, and why". It is the first thing to run when a
settings change is refused, because a refusal otherwise shows up only in the daemon's log. It asks
`libkbase` the same question the socket asks, needs no privilege, and prints one line, for example:

> alice: uid 1001, primary gid 1001, not in wheel — permitted ping, the firewall list and its
> knocks; \`firewall\` only where polkit grants io.kdos.firewall.set and \`accent\` and \`splash\`
> only where it grants io.kdos.accent.set, each without a prompt (the shipped policy: the accent
> and the splash from an active session at the machine), otherwise refused

polkit's half is named and not asked: polkit answers about a process, and there is no process to
ask it about. The command exits 0 when the group rule admits the three changes and 1 otherwise.

The other flags run a verb's own rules without the socket. That is the only way to test them,
because the socket's check needs two different users to exercise. They grant nothing, because the
binary is writing to an `/etc` the person running it could already write to.

Environment variables point the binary at a test tree:

- `KDOS_POWERD_ETC` replaces `/etc`. A daemon pointed at another `/etc` leaves the kernel's
  ruleset, `sshd`, Samba, the boot menu and the login screen alone.
- `KDOS_POWERD_NFT`, `KDOS_POWERD_BOOTCTL` and `KDOS_POWERD_SAMBA` name stand-ins for `nft`,
  `kdos-bootctl` and Samba's service script (unset, nothing is run).
- `KDOS_POWERD_GREETER` and `KDOS_POWERD_SDDM_HOME` name the greeter sets and a home to copy them
  into.
- `KDOS_POWERD_SOCKET` moves the socket.

## kdos-energyd

`kdos-energyd` does per-application energy attribution: it tells you which application is using
the processor's power.

Measuring the processor's energy is routine: the kernel exposes the counter under
`/sys/class/powercap`. Attribution is the hard part on an ordinary Linux desktop. An application
is dozens of processes in scattered groups, and nothing owns enough of the system to name them. On
KDOS every boxed application (one running in its own
[box](../06-reference/glossary.md#box), a rootless container) runs under a known name, listed in
`/usr/share/kdos/alien-apps`, so the attribution starts from an identity rather than a guess.

The socket takes three verbs:

| Verb | Answers |
|---|---|
| `ping` | `ok` |
| `report` | The text report |
| `report-json` | The same report as one JSON object |

The command-line client is `kdos-energy`:

```sh
kdos-energy [--json|ping]
```

`kdos-energy` prints the report (or JSON with `--json`) and exits 0. It exits 1 when the daemon is
not running or answered `err`, and 2 on bad usage. An `err` answer goes to standard error. When
the daemon is not running on a machine with a RAPL counter, the client suggests `service start
energyd` (see [Starting and stopping one by hand](#starting-and-stopping-one-by-hand)). On a
machine with none, most virtual machines among them, `56_energyd.sh` never starts the daemon, and
the client says that there is no RAPL energy counter instead.

System Monitor's KDOS sensors (`ksystemstats-kdos`) read `report-json`. Each row there carries the
display name, and beside it `app` and `box` (`null` for a process in no box), so a reader that
groups by box never parses the display string.

Answers go to root and `wheel` only: on a multi-user machine this list is what everyone else is
running.

This is the report the test fixture in `testing/fixtures/energy` produces (thirty seconds of
recorded samples) when replayed with the fixture's own application table, as the test suite runs
it:

```sh
KDOS_ALIEN_APPS=testing/fixtures/energy/alien-apps \
    kdos-energyd --fixture testing/fixtures/energy
```

Without that table the host's `/usr/share/kdos/alien-apps` names the processes instead, and the
rows differ. Its rows, with the 20-cell bar each prints between the share and the `gpu` column
left out here:

```text
KDOS energy  —  30 s of samples, RAPL package-0

  firefox-esr (appbox kdos-apps)          75.5%  gpu 75.0%
  kwin_wayland                            15.4%  gpu 25.0%
  gimp (appbox kdos-apps)                  0.4%  gpu  0.0%
  short-lived and exited processes         8.7%
```

and the notes it prints under them, one line each:

- `shares are of ATTRIBUTABLE energy — 57% of the package total; the rest is the idle floor`
- `idle floor 15.00 W, the lowest average power seen in 3 samples (still falling — early shares
  read low)`
- `an uncore domain is present, so the integrated GPU's energy is already counted`
- `the gpu column is engine TIME from drm fdinfo, never energy`
- `relative only. RAPL cannot see the panel, the radio or the disk, so there are no watt-hours
  here.`

Figures are shares, never watt-hours. The counter (Intel [RAPL](../06-reference/glossary.md#rapl),
read from `/sys/class/powercap`) measures the processor package. It cannot see the screen, which
is the largest single draw on a laptop, nor the radio, the storage or a discrete graphics card.
"This application was 41% of attributable CPU energy today" is a measurement; "this application
used 12% of your battery" would be a guess presented as a unit.

The daemon samples every ten seconds. The interval is fixed and not configurable, for the reason
given below, and it is short enough to stay far inside the counter's wrap period. Seven rules each
change the answer. In them, a domain is one part of the machine that the counter measures on its
own, such as a processor package or the cores inside it.

- Nested domains are dropped. The power interface lists a package beside that package's own
  sub-domains, so summing the list counts the cores twice (in the fixture, a 15 W idle floor
  becomes 26.25 W). A domain inside another's directory is a sub-domain and is skipped. The
  platform-wide `psys` domain goes the other way: it contains the packages, so where it exists it
  replaces them.
- The counter wraps, roughly every half hour at a laptop's power draw. A naive subtraction would
  produce one enormous negative reading with nothing in the output saying so. The daemon reads each
  domain's `max_energy_range_uj` and corrects a single wrap per window.
- A window the machine slept through is dropped. The daemon compares how far `CLOCK_BOOTTIME` and
  `CLOCK_MONOTONIC` moved across each window; a difference over one second means a suspend inside
  it. The counter after a resume runs from wherever the firmware left it, so the delta across one is
  a wrap that never happened or a reset read as one. Such windows are counted and left out, and the
  report says how many (`suspended_windows` in the JSON).
- The idle floor is subtracted before anything is attributed. A processor draws power with
  nothing running, and a share model that ignored this would report a machine sitting at a login
  prompt as 90% one process. The floor is the lowest average power seen, and it is printed with the
  answer; with fewer than 30 samples the report says the floor is still falling.
- The floor is applied when the report is made, not per sample window. The floor can only fall,
  so charging each window the floor as it stood then would throw away the first window, which is
  usually the busiest because something has been launched. Each application carries weighted sums
  and the report subtracts once, with the floor as it finally stands.
- The denominator is the whole system's energy, not the sum of surviving processes. A build that
  starts and exits inside one window is gone by the next sample, and dividing by the survivors would
  hand its energy to them. That difference gets its own line: *short-lived and exited processes*.
- The graphics column is engine time, never energy. Nothing on the machine says what GPU time
  cost in joules. On integrated graphics it is already inside the package figure (the report says
  so when an `uncore` domain exists); on a discrete card it is outside the counter entirely, and
  the report says that instead. A driver that publishes no per-client statistics gets no column
  rather than a column of zeroes.

**How a process is matched to a box.** A process's box is found by walking its parents to the
container supervisor that started it, not from its cgroup (the kernel's grouping of processes for
resource limits). The cgroup does not name the box reliably: a box started where rootless podman
could write no cgroup of its own sits in its parent's, and one started in a login the user owns
sits in a cgroup named by its container's ID or a scope named when the box was created.

**Why a daemon rather than a one-shot command.** There are two reasons. The counter runs freely,
so a one-shot command could only report what happened while it was watching. The counter is also
readable only by root since Linux 5.10, because the PLATYPUS side-channel attack showed that
fine-grained unprivileged reads can recover cryptographic keys.

What leaves this daemon is a per-application percentage over minutes. The raw counter and the
sampling interval are never republished, and no client can ask for a shorter interval. There is no
write path into the power interface at all.

**Machines without a counter.** The init script skips the daemon when no
`/sys/class/powercap/*/energy_uj` is readable, which covers most virtual machines and every
non-x86 processor. The daemon itself also refuses to start there, naming the powercap path in its
log. A daemon sampling an unreadable counter would report a machine that uses no energy, which
reads as "nothing is draining the battery". `kdos doctor` tells the two cases apart: a machine
with no energy domain at all, and a daemon that is not running.

**Testing it.** `kdos-energyd --fixture <dir> [--json]` replays recorded snapshots through the
same sampler and report, and prints the result. The snapshots are the directories `<dir>/0`,
`<dir>/1`, … each holding a `proc` tree, a `powercap` tree, an optional `dt` in seconds and an
optional `slept`, the seconds the machine was suspended inside that step's window.
`KDOS_ENERGY_PROC` and `KDOS_ENERGY_POWERCAP` point the reader at other `/proc` and powercap
trees, and `KDOS_ALIEN_APPS` at another application-name table.

## kdos-oomd

`kdos-oomd` kills the process that is starving the machine of memory, before the desktop freezes.
"OOM" is short for "out of memory".

The kernel has its own out-of-memory killer, but it fires when an *allocation fails*. On a machine
with swap that is often minutes after the desktop stopped responding, the whole session spent
thrashing while the kernel still had pages to hand out. (Swap is storage the kernel moves memory
pages out to when memory is full, and thrashing is a machine spending its time moving pages in and
out.) The kernel's pressure interface ([PSI](../06-reference/glossary.md#psi), in
`/proc/pressure/memory`) reports instead that the machine is *stalling* on memory, which is what a
frozen desktop feels like. Boxed applications make this likely: a browser and a 3D slicer on one
modest machine.

### How it decides

The rules below are listed in this order: when the daemon wakes, whether it kills at all, which
processes it never touches, which process it picks, how the kill is carried out, and how often it
scans.

- It waits on the kernel; it does not poll. It writes the trigger `full 150000 1000000` into the
  pressure file (150 ms of full stall within a one-second window, meaning every runnable thread was
  stuck on memory for 15% of the last second) and sleeps until the kernel signals it. A sampling
  loop would itself compete for processor time with the stall it is trying to notice.
- A stall kills only when memory is short. When the trigger fires the daemon reads
  `/proc/meminfo` and kills nothing unless `MemAvailable` is at most 10% of `MemTotal`, or at most
  25% when swap is exhausted (`SwapFree` at most 2% of a non-zero `SwapTotal`). A machine with no
  swap keeps the 10% line alone, and a `/proc/meminfo` that cannot be read leaves the stall as the
  only test.

  The stall alone is not enough because a single busy process stalls every task that wants to run
  while it waits on reclaim itself. Reclaim is the kernel freeing memory pages for reuse, and the
  page cache is its in-memory copy of file contents. A copy streaming gigabytes through the page
  cache, such as the installer's `rsync`, fires the trigger with most of memory available and
  nothing else asking for any; killing it would free nothing anyone was short of. A process pushing
  the working set out is the case that also takes `MemAvailable` down.

  The line rises to 25% once swap is full because the 10% line is then never reached. No anonymous
  page (memory that is not a copy of any file) can leave memory, reclaim drops the live system's own
  program files and reads them straight back from the squashfs, and `MemAvailable`, which counts
  those files as reclaimable, stays near a fifth of `MemTotal` while every task stalls. The line is
  raised rather than dropped: pages swapped out once stay in zram after memory frees up, so a copy
  on a machine whose swap filled earlier, with most of memory available, is still the busy-process
  case.
- A process can be protected by its `oom_score_adj`. A process whose
  `/proc/<pid>/oom_score_adj` is -500 or lower is never a victim; -1000 is the kernel's "never
  kill" and -500 is the threshold other user-space killers honour. Only root can lower the value,
  and a child inherits it, so a root program shields everything it will start by lowering its own
  first (`choom -n -1000 -p $$` in a shell). This is the contract a program uses to keep work it
  must finish out of reach; no program outside the desktop is protected by name.
- The desktop is never a victim. Protected are process 1, kernel threads, the daemon itself, every
  process whose name starts with `pipewire`, and these by process name: `kwin_wayland`,
  `kwin_wayland_wr`, `plasmashell`, `ksmserver`, `kded6`, `plasma_session`, `kglobalacceld`,
  `kscreenlocker_g`, `Xwayland`, `xdg-desktop-por`, `polkit-kde-auth`, `ksecretd`, `sddm`,
  `sddm-helper`, `sddm-greeter-qt`, `elogind`, `turnstiled`, `dbus-daemon`, `ksvc`, `kdos-powerd`,
  `kdos-energyd`, `kdos-oomd`, `kdos-settingsd`, `accounts-daemon` and `wireplumber`. Killing the
  compositor to save the desktop is not a trade, and killing the audio session manager leaves a
  machine whose sound stopped for no visible reason.
- Every name in that list is a process name as the kernel keeps it, which is at most 15 bytes. The
  kernel cuts the executable's name there, so `kwin_wayland_wrapper` is `kwin_wayland_wr`,
  `kscreenlocker_greet` is `kscreenlocker_g`, `sddm-greeter-qt6` is `sddm-greeter-qt` and
  `polkit-kde-authentication-agent-1` is `polkit-kde-auth`. A name spelled in full would match
  nothing, and the process it was meant to spare would be the first one chosen.
  `xdg-desktop-por` is every portal at once, the front end and the KDE back end. The greeter's
  names run only before a login and the lock screen's only while the screen is locked; protecting a
  name that is not running costs nothing.
- A box over its declared memory budget goes first. A box profile's `memory` key is passed to
  the container, and the kernel enforces it in the cgroup the box gets when it starts in a login
  the user owns; this rule makes the key count under memory pressure as well, before the kernel's
  limit is reached (see
  [Memory and grants](kdos-appbox.md#memory-and-grants)). The daemon adds up the resident
  memory of each box's processes, and when a box is over its budget the largest process in that box
  is the victim. Budgets come from each user's own box profiles,
  `/home/<user>/.config/kdos/boxes/<box>.conf`; `KDOS_BOX_PROFILES`, when set, replaces that search
  with one directory (the test suite uses it). The daemon reads a profile as root out of a tree its
  owner controls. It opens each directory below `/home` without following a link, and reads the
  file only when it is a regular file, opened without blocking. A profile reached through a link,
  or one that is a FIFO (which would hold the daemon at the moment it has to act), counts as no
  budget.
- Otherwise boxed processes are preferred, but not absolutely. A boxed application is the likely
  culprit, is supervised, and relaunches in seconds, while a host process is more often session
  state. The largest boxed process is chosen when it holds at least half the resident memory of the
  largest eligible process overall; otherwise the largest process overall goes. An absolute
  preference would kill a small boxed helper while a host process many times its size kept the
  machine stalled.
- The victim is named by its box. Identity comes from the same container-supervisor walk in
  `libkproc` that `kdos-energyd` uses.
- The memory comes back immediately. The daemon takes a handle on the process first (a pidfd,
  so the next step cannot land on a recycled process id), sends SIGKILL, then calls
  `process_mrelease` to free the victim's memory at once rather than whenever it is reaped. On a
  kernel without that call the release is skipped and the kill stands.
- At most one scan every ten seconds. The cool-down starts when a firing finds memory short and
  scans `/proc`, not when a kill succeeds, so a scan that finds nothing killable does not rescan
  every entry in `/proc` once a second on a machine that is already stalling. A firing that finds
  memory not yet short reads only `/proc/meminfo` and starts no cool-down, so the next firing of the
  same incident, once memory is short, can still kill before the kernel's own killer does.

The daemon shields itself from the emergency it watches: at start-up it sets its own
`oom_score_adj` to -1000 and locks its memory with `mlockall`, which keeps its pages from being
swapped out.

Each kill is logged with the victim, the ten-second pressure averages and the memory available
when it chose, in the form
`kdos-oomd: killed <name> [(appbox <box>)] (pid <pid>, <size> MB) — memory pressure avg10 full=<f> some=<s>, <avail> of <total> MB available`.
A trigger that finds memory not short logs nothing.

### The socket

The socket only reports the daemon's state. Nothing in the protocol names a process, so
there is nothing to aim. The socket takes no argument and answers root, `wheel` and any process
of a user who has the active session on a seat:

| Verb | Answers |
|---|---|
| `ping` | `ok` |
| `status` | `ok trigger 'full 150000 1000000', kills <n>` and, after the first kill, `, last: <name> [(appbox <box>)] (pid <pid>, <size> MB)` |
| `protected` | `ok` and the protected names, space-separated, the prefix rule last as `pipewire*` |

The active-session answer comes from elogind's `sd_uid_get_state()`, read through `libelogind`.
The daemon opens that library at first use rather than linking it. The daemon exists for the
minute memory runs out, and a session library that is missing or broken must cost only the
active-session user's read access and never the killer. Root and `wheel` never reach that question.

Two programs read the socket:

- `kdos doctor` reports whether the socket is present and lists the protected names that are not
  running, naming those that run only at certain times.
- `kdos-notice` reads `status` to say how many processes have been killed since boot.

### Testing it

There are three ways to check the daemon: a dry run over recorded data, two flags that print its
rules, and a script that runs out of memory on purpose in a virtual machine.

**The dry run.** `kdos-oomd --fixture <dir>` reads a recorded `/proc` tree, prints the process it
would kill as `would kill <name> … (pid <pid>, <size> kB)` with the recorded pressure, and signals
nobody. Its exit status and output depend on the tree:

- It exits 0 when there is a candidate and 1 (printing `no candidate`) when there is none.
- A tree whose `meminfo` does not show memory short, by the rule in
  [How it decides](#how-it-decides), prints `no kill: <avail> of <total> kB available` and exits
  1, the answer the daemon gives a trigger there.
- A tree without a `meminfo` is judged on the stall alone.

**The flags.** `kdos-oomd --protected` prints the protected names one a line, the prefix rule
last, which is what the check that holds each name to 15 bytes reads. `kdos-oomd --explain <user>`
prints whether that user may read the socket and why, and exits 0 when permitted.

**The real path.** `testing/oomd-fire.sh` exercises the real path in a booted virtual machine. It
runs two rounds:

1. It allocates and touches memory until the trigger fires, then asks the socket what happened
   rather than watching the allocating process die (the kernel's own killer would also have got
   it, later). A passing run shows `status` going from `kills 0` to
   `kills 1, last: <name> (pid <pid>, <size> MB)` while the script that started the allocation
   keeps running.
2. It holds a process under a cgroup's `memory.high` so the trigger fires while `MemAvailable` is
   still high, and exhausts memory with another inside the ten-second cool-down. The round passes
   when the daemon still kills and the kernel's `Out of memory` count in `dmesg` does not rise.

That run has one large process to choose; which process the daemon picks on a busy desktop is what
`--fixture` tests.

## kdos-packd

`kdos-packd` is the only program on the system that mounts an application
[pack](../06-reference/glossary.md#pack). A pack is a signed, read-only
[EROFS](../06-reference/glossary.md#erofs) image, which is a single file holding a whole directory
tree. It holds an application, a runtime the application depends on, or data. Mounting a pack makes
its contents appear as a directory.

[Packs and boxes](../03-architecture/packs-and-boxes.md) explains how packs are built, verified and
combined into a box. This section covers the daemon: what you can ask it, where it keeps its files,
how it checks a pack before installing it, and how it keeps an earlier version to go back to.

A client sends one of these verbs over the socket `/run/kdos-packd.sock`:

| Verb | Does |
|---|---|
| `list` | Every pack the machine can see: id, version, kind, state (`mounted`, `installed` or `available`), size in bytes, and origin (`store` or `medium`), tab-separated, then `ok` |
| `info <id>` | One pack's metadata, then its `state`, `origin` and, when mounted, `mountpoint` |
| `mount <id>`, `unmount <id>` | Mount or release a pack. A pack still used by a box is not unmounted |
| `compose <box> <id>…` | Build a box's overlay stack from 1 to 32 packs. Ids past the 32nd are ignored rather than refused. A box is its name and the caller's uid, so two users' boxes of one name are two stacks |
| `decompose <box>` | Tear the caller's box of that name down |
| `install <file> [<index>]` | Copy a pack out of the staging directory, verify the copy and move it into the store. `<index>` is a second staged file name, a signed index with its signature staged as `<index>.sig`; the daemon reads no index a request does not name |
| `remove <id>` | Take a pack out of the store |
| `rollback <id>` | Return to a retained earlier version |
| `graft <id>`, `ungraft <id>` | Place a data pack's contents where its consumer looks for them, or remove them (a [graft](../06-reference/glossary.md#graft)) |
| `ping` | `ok` |
| `status` | Tab-separated lines: `store`, `medium` and `staging` directories, `retain` count, mount `route` (`file-backed`, `loop device`, or `not yet used`), `packs` (installed, available and mounted counts), `boxes` (how many are composed, every user's), and a `box` line for each composed box (name, merged root, `ephemeral` or `persistent`), then `ok` |

Every verb answers root and `wheel` only. These are the programs that send them:

- Launching a boxed application sends `info` for the pack's environment and `compose` for its box.
- `kdos-box start` sends `compose`, and refuses to start a pack box the daemon does not compose:
  with the daemon gone, the reason names it. `kdos-box stop`, the box's keeper when the box
  stops, `kdos-box rollback` and `kdos-box remove` send `decompose`, so a pack box that is down
  holds no stack.
- `kdos-appbox genlaunchers --packs` sends `list` and then `mount` for each installed pack.
- `kdos app import`, `kdos-appbox import` and `kdos-box import` copy a pack into the staging
  directory and send `install`. An import of a data pack also sends `graft`.
- Discover's KDOS backend sends `list` and `info` to show the packs, and `graft`, `ungraft` and
  `remove` when a person installs or removes one.
- `kdos-appbox status` and `kdos doctor` ask for `status`, and `kdos doctor` reports the mount
  route.

`kdos app install` and `kdos app remove` build and delete container images and ask this daemon
nothing. No program on the system sends `unmount` or `rollback`. Those two verbs are reached only
by a client that speaks the socket directly.

An id is 1 to 63 characters from `[A-Za-z0-9._-]`, the first a letter or a digit. Anything else
is refused before it is looked up. This is libkbase's one name rule, `kb_name_ok`, and
`kdos-appbox`, `kdos-boxsock` and `ksvc` apply the same rule to a box name and a service name.

The daemon keeps its files in these places:

| Path | What |
|---|---|
| `/var/lib/kdos/packs` | The store; the current version of a pack is `<id>.kpack` |
| `/var/lib/kdos/packs/staging` | Where an unprivileged download lands; mode 01777, set when the daemon starts |
| `/var/lib/kdos/packs/mnt` | Mountpoints |
| `/mnt/iso/packs` | Packs on the boot medium |
| `/var/lib/kdos/packs/pack-manifest` | Every graft made, so an ungraft removes exactly what was added; in the shared store, so at start the daemon makes every host graft it names that this root lacks |
| `/var/lib/kdos/packs/pack-manifest.ungrafted` | The paths an ungraft dropped, so the other slot unlinks its own copy of each at its next start |
| `/etc/kdos/keys/packs` | The keys packs are verified against, separate from `/etc/kdos/keys`, which is `kpkg`'s package-repository ring |
| `/etc/kdos/packd.conf` | Configuration |

Environment variables can move those paths and tighten the signature rule. The daemon reads them
in normal operation, not only in fixture mode. The init script sets none of them:

| Variable | Effect |
|---|---|
| `KDOS_PACK_STORE`, `KDOS_PACK_MEDIUM`, `KDOS_PACK_MANIFEST` | Replace the store, the boot-medium pack directory and the graft record |
| `KDOS_PACK_HOME`, `KDOS_PACK_SHARE` | Replace the caller's home directory and `/usr/share` as graft and box-upper destinations |
| `KDOS_PACK_RETAIN` | Overrides `retain` in `packd.conf` (below); a negative value counts as `0`, as it does in the file |
| `KDOS_REQUIRE_SIG` | Refuse every unsigned pack at install (`<id> is unsigned and KDOS_REQUIRE_SIG is set`), for a machine that installs only what it can attribute |

All of them are also listed in
[Filesystem and IPC](../06-reference/filesystem-and-ipc.md#environment-variables).

### Installing and verifying

Installing a pack means moving it into the store, the directory of installed packs, which only
root can write. An ordinary program cannot write there. It puts the downloaded file in the staging
directory, which every user may write to, and asks the daemon to `install` it. The daemon takes
its own copy, checks that copy and only then makes it the installed pack.

**The client never names a path, with one exception:** `install` takes a file name inside the
staging directory. A name containing `/`, the name `..`, an empty name, or a name with a character
outside `[A-Za-z0-9._-]` is refused.

`status` publishes the staging directory and the retention count, so a program writing a download
into the store does not have to work either out for itself. A second definition of where an
unprivileged write is allowed is the kind of thing that drifts.

**The daemon checks its own copy.** Verification happens in the daemon, where the mount happens,
because a client that verified and then asked a daemon to mount would have verified nothing.

The daemon first copies the staged pack into a private root-owned file in the store. When the
request names a staged index, it copies that and its `<index>.sig` too. The copies are
`.install.part` and `.install-index.part`, mode 0644, and everything after reads the copies. The
staged file belongs to whoever put it in a directory every user may write, so a check on it would
say nothing about the bytes a later read found.

A staged symlink (a file that points at another file), or anything other than a regular file, is
refused with `err cannot read <name> from the staging directory`.

An install therefore needs free space in the store for a second copy of the pack while it runs.

The copy is then checked by the first of these rules that applies. A SHA-256 is a checksum, a
short number computed from a file's bytes that changes if any byte does. The ring is the set of
keys the machine trusts for packs, the directory `/etc/kdos/keys/packs`.

1. If the staging directory held a `PACKAGES` index whose signature is good and which lists this
   pack, the pack's SHA-256 must match the index entry. A mismatch is refused
   (`<id> does not match the signed index`).
2. Otherwise the pack's own signature block is checked against `/etc/kdos/keys/packs`. A good
   signature is accepted. A bad one, a hash mismatch, or a signature by a key the ring does not
   hold is refused.
3. A pack with no signature at all is accepted and logged as unsigned, unless `KDOS_REQUIRE_SIG`
   is set.

A pack that passes has its copy renamed to `<id>.kpack`, and only then is the staged file deleted.
A refused install deletes the copies and leaves the staged file where it was.

**When a pack is verified again.** A pack in the store was verified when it was written and only
root can write the store, so it is not re-hashed at each mount. A pack on the boot medium was
never installed, so it is verified at its first mount. There a bad signature, a hash mismatch or a
missing key is refused, and an unsigned pack mounts.

Every pack is mounted read-only with `nosuid` and `nodev`, and a data pack with `noexec` as well.
These are standard mount options: `nosuid` ignores the marks that let a program run with another
user's rights, `nodev` ignores device files, and `noexec` refuses to run programs from the mount.

**What the daemon does at each request and at start-up.** The list is rescanned on every request,
so a medium pulled out between two requests is not still offered. At start-up the daemon does three
things:

1. It adopts whatever packs and boxes are already mounted, so a restart while boxes are running
   does not lose track of them. Each box's overlay under `/run/user/<uid>/kdos/boxes/<box>/root`
   names its packs in `lowerdir`, and the box and the references it holds on each pack are
   rebuilt from that: `status` lists it, and `install`, `remove` and `rollback` stay refused for
   its packs. An overlay over a pack the daemon has not mounted is left out and logged. The mount
   route `status` reports is the one an adopted pack came by: `loop device` when its source in
   `/proc/mounts` is a `/dev/loop` device, `file-backed` otherwise.
2. It gives back to its user every box directory in a home,
   `~/.local/share/kdos/boxes/<box>`, and every directory above it, that is root's: the account
   with a uid from 1000 to 59999 and the directory owned by root are the test.
3. It then makes every host graft the store's `pack-manifest` names for a data pack in the store
   and this root lacks, with any parent directory the link needs. A data pack grafted from the
   other A/B slot is therefore in place in this one. (An A/B machine holds two copies of the
   system, its [root slots](../06-reference/glossary.md#root-slot), and both share the one
   store.) See
   [Grafts and data packs](../03-architecture/packs-and-boxes.md#grafts-and-data-packs).

**An install replaces the old version safely.** What happens to the old version depends on whether
anything is using it:

- If the old version is mounted but not in use, it is unmounted before the file is swapped, so the
  next compose reads the new file.
- If it is composed into a box, the install is refused
  (`<id> is composed into <n> box(es) — stop them, then install`), the same rule `remove` and
  `rollback` apply.

Without this, a box composed after an update would put the new application's layer over the old
runtime's still-mounted files, and the application would fail on a library only the new runtime
carries. The version being replaced is kept as `<id>-<version>.kpack` beside the new `<id>.kpack`.

### Retention and rollback

The store can keep earlier versions of a pack, so that an update can be undone.
`/etc/kdos/packd.conf` sets how many superseded versions of each pack the store keeps:

```ini
retain = 1
```

| Value | Effect |
|---|---|
| `1` (shipped) | The most recent update can be undone |
| `0` | Nothing is kept; `rollback` answers `err no earlier <id> is kept` |
| Up to `8` | That many, newest first by version; higher values are treated as 8 |

The daemon reads `retain` from the file once, when it first needs it, and keeps that value for the
rest of its life. After changing the file, restart the daemon with `service restart packd`.
`KDOS_PACK_RETAIN`, when set, is read on every use.

**When old versions are deleted.** The sweep that deletes older versions runs after an install and
at no other time, so nothing deletes a rollback while somebody is deciding whether to use it.

**What `rollback` does.** It works in three steps:

1. It keeps the current file as `<id>-<version>.kpack`.
2. It renames the newest retained version into its place. "Newest" is by version comparison, as
   the sweep keeps them, so `1.10` is newer than `1.9`.
3. It answers `ok <id> <current> -> <restored>`.

The version rolled away from stays in the store under its own version. A retained copy of the
installed version itself, left by installing the same version again, is never the one restored.
With nothing else retained the answer is `err no earlier <id> is kept`.

**Which file is which.** The store's row for an id is `<id>.kpack` and no other file. A retained
`<id>-<version>.kpack` is material for `rollback` and is never listed, mounted or composed.

The sweep and `rollback` count a file as a retained version of an id only when its own metadata
names that id. The file name cannot settle it, because an id may contain `-`: `foo-bar.kpack` is
the installed pack `foo-bar`, not a version `bar` of `foo`.

### Diagnosis and testing

You can try the daemon's decisions on a scratch store, without root and without mounting
anything. A [fixture](../06-reference/glossary.md#fixture) is recorded or made-up data that stands
in for the real system.

`kdos-packd --fixture <store> [medium]` does the following, mounting nothing:

- it lists the packs in a scratch store with their signature state;
- it composes each application pack;
- it grafts each data pack, printing each graft's destination;
- it prints the result.

Two variables adjust that run. `KDOS_PACKD_VERBOSE` shows its log lines, and `KDOS_KEYS` points
it at another key directory. The daemon reads `KDOS_KEYS` only in fixture mode. The `kdos-pack`
tool reads it in normal use, to choose the ring its `verify` and `info` check against (default
`/etc/kdos/keys/packs`).

Two more flags test grafting over a scratch store:

- `kdos-packd --fixture-graft <store> <id> [<uid>]` is the `graft` verb, from `<uid>` when it is
  given and from the caller otherwise, and `kdos-packd --fixture-ungraft <store> <id>` the
  `ungraft` verb.
- `kdos-packd --fixture-start <store>` is the start-up re-graft.

Each mounts nothing but writes the links and the record for real, under `KDOS_PACK_SHARE` (instead
of `/usr/share`) and `KDOS_PACK_HOME` (instead of the caller's home). Two share directories over
one store stand for the two slots of an A/B machine.

`kdos-packd --fixture-install <store> <name>` is the `install` verb, with no index, for `<name>`
in `<store>/staging`. It prints the reply the socket would give, `ok` or `err` and its message.

Four more test what a restart and a compose do to a home:

- `kdos-packd --fixture-adopt <store> <mounts>` is a restart over a copy of `/proc/mounts`: it
  prints the `status` reply, each pack's reference count, and the refusal `rollback` gives a pack
  an adopted box holds.
- `kdos-packd --fixture-userdir <base> <rel> <uid>` makes `<rel>` below `<base>` the way a compose
  makes a box's directories, each component handed to `<uid>` and none made through a link.
- `kdos-packd --fixture-repair <home> <uid>` is the start-up repair of one home.
- `kdos-packd --fixture-overlay <dir> <uid> [unmount|plain]` composes a box `t` over `<dir>/lower`, and
  between the walk and the mount swaps its root, upper and work directory for links to
  `<dir>/victim`, `victim-up` and `victim-wk`; the mount must land on the box's own directories.
  With `unmount` it mounts with no swap and then unmounts once with the box directory a link to
  `<dir>/victim-m`, which must be refused, and once without. With `plain` it only mounts, over
  the KDOS kernel's overlay defaults (`index` and `metacopy` on), so a test can change the layer
  between two mounts the way a rollback does.

The last three change ownership, and `--fixture-overlay` mounts, so they mean something only as
root or as the root of a user namespace that maps a second uid and may mount.

The two mount routes, reference counting and adoption of existing mounts at start-up are described
in [Packs and boxes](../03-architecture/packs-and-boxes.md).

## kdos-settingsd

`kdos-settingsd` sets the machine's name, clock, time zone, locale and keyboards. A locale is the
language and regional formats a program uses. The daemon is reached on the system bus.

KDE does not write these settings to files itself. It calls three interfaces that systemd defined:
`org.freedesktop.hostname1`, `org.freedesktop.timedate1` and `org.freedesktop.locale1`. KDOS has
no systemd, so this daemon answers for them. It serves every method and property of the three
interfaces except hostname1's `Describe`, which nothing on the system calls. A fourth interface,
`io.kdos.Dns1`, is KDOS's own (see [Encrypted DNS](#encrypted-dns)). The daemon is C on `basu` and
`libkbase` and links no glib and no Qt.

Its callers are:

- System Settings' Date & Time page, which saves through timedate1 and nothing else.
- plasma-setup, which uses all three on an OEM first boot. That is the first start of a machine
  installed with no account, where the first person to start it sets it up.
- The login screen's compositor, which runs `kwin_wayland --locale1`, takes its keyboard layout
  from locale1 and follows it when it changes.
- startplasma, which puts locale1's layout into each session's environment (`XKB_DEFAULT_*`). KWin
  uses that only when the account's `kxkbrc` cascade names no layout.
- System Monitor's OS sensors, which read hostname1.

`kxkbrc` is the file KDE keeps keyboard layouts in. KDE reads an account's own copy first and the
system-wide one behind it, and that order is the cascade. The installer writes the system-wide
`/etc/xdg/kxkbrc`, and this daemon rewrites it on every locale1 layout change. A layout changed
through locale1, plasma-setup's on an OEM first boot included, therefore reaches the login screen,
the session and the lock screen of every account that has no `~/.config/kxkbrc` of its own. An
account whose own `kxkbrc` names a layout keeps it.

What a person sees of the daemon, page by page, is in
[KDOS's settings pages](kdos-settings.md#kdos-settingsd).

### Where each setting is kept

This part is for when you want to know which file a setting ends up in, or why a change did or did
not take effect.

Each setting is kept in the file the rest of the machine already reads, and nothing is cached.
Every getter reads its file, so a value the installer or a person with an editor wrote is what the
next caller sees.

| Setting | File |
|---|---|
| Static hostname | `/etc/hostname`, which `05_hostname.sh` gives the kernel at boot; the `127.0.1.1` line of `/etc/hosts` follows the name, because musl resolves the machine's own name from that file and nothing else before the DNS |
| Pretty name, icon, chassis, deployment, location | `/etc/machine-info` |
| Time zone | `/etc/localtime`, a symlink into `/usr/share/zoneinfo`, and `/etc/profile.d/20-timezone.sh`, which exports `TZ=':/etc/localtime'` |
| Wi-Fi country | `/etc/modprobe.d/kdos-regdom.conf`, from the zone |
| Network time | Whether `/etc/service.disabled/chrony` exists |
| Locale | `/etc/locale.conf`, bare `NAME=value` lines, which SDDM puts into every session. Plasma's session start then exports the account's own Formats from `~/.config/plasma-localerc`, and it writes the session's `LANG` there at the account's first login, so a system `LANG` reaches an account that has never logged in, and the others only through their Region & Language page; `SetLocale` refuses with `InvalidArgs` a value that is not `C`, `C.UTF-8`, `POSIX` or `ll[_CC][.UTF-8\|.utf8][@modifier]` whose language has a file in `/usr/share/i18n/locales/musl` or a directory in `/usr/share/locale`, and a `LANGUAGE` element of any other shape (no codeset) or language, so a typo never reaches every session. The territory is not checked, because plasma-setup's language page sends `LANG=<ll_CC>.UTF-8` for every language Plasma is translated into and most have no musl-locales file. A value already in the file is read as written |
| Console keymap | `/etc/keymap`, which `kdos-getty` loads on every console, and its copy `/boot/efi/EFI/kdos/keymap` (below) |
| Graphical keyboard | `/etc/kdos/xkb.conf` (`XKBMODEL`, `XKBLAYOUT`, `XKBVARIANT`, `XKBOPTIONS`), never under `/etc/X11`; and the same layout in `/etc/xdg/kxkbrc` (`[Layout]` `LayoutList`, `VariantList`, `Model` and `Options` with `ResetOldOptions=true` when set, `Use=true`), written whole on every layout change and removed for an empty layout, because KWin and the lock screen read the kxkbrc cascade before the environment `xkb.conf` reaches them through |

The notes below explain the rows that need more than a file name.

**Both halves of a time zone are written or the call fails.** The two halves are the
`/etc/localtime` link and the `TZ` variable. [musl](../06-reference/glossary.md#musl), the C
library KDOS uses, reads `TZ` where it is set, and every login sets it once the installer or the
daemon has chosen a zone. Writing only the link would therefore leave every new login reporting
the old zone.

`TZ` is written in the colon form, `:/etc/localtime`:

- It points musl at the link itself, the one value that cannot drift from it.
- It is the form Qt reads as "follow `/etc/localtime`".
- It is what moves the programs already running. KDOS's musl re-reads the file a path-form `TZ`
  names on the next `tzset()` once it has been replaced (see
  [musl's port note](../../../ports/core/toolchain/musl/kfs.md#patches)). Qt calls `tzset()`
  before every local time, so the panel clock and every Qt or KDE program take the new zone at
  their next update.

The link is replaced by `rename()`, so a program never finds it missing. A C program that never
calls `tzset()` keeps the zone it started with.

**The Wi-Fi country follows the zone.** A Wi-Fi radio has to know which country it is in, because
each country allows different channels and power. The kernel's wireless layer starts in the
"world" regulatory domain, which keeps every 5 GHz DFS channel (one shared with radar) closed and
caps transmit power until something names a country. Some drivers never take a country from an
access point. So the daemon takes it from the time zone:

1. It looks the zone up in `zone.tab`, which maps each zone to exactly one country code.
2. It writes `options cfg80211 ieee80211_regdom=<CC>` to `/etc/modprobe.d/kdos-regdom.conf` for
   the next boot.
3. It runs `iw reg set <CC>` for this boot.

A zone with no country, such as `UTC`, removes the file and runs `iw reg set 00`. The running
radio then returns to the world domain at once, rather than keeping the previous country's
channels and power until the next boot. If either step fails, the zone is still set: a machine
with no radio still has a time zone. The installer writes the same file from the zone chosen
during installation.

**An empty layout follows the console.** XKB is the keyboard description the graphical desktop
uses, and a console keymap is the one the text console uses. The installer writes the console
keymap alone and the
shipped `xkb.conf` leaves `XKBLAYOUT` empty. locale1's `X11Layout` is then the layout nearest
`/etc/keymap`, and the login screen has the installed keyboard from the first boot. A derived
layout is given only when `xkeyboard-config` carries it, because KWin falls back to US for a
layout it cannot compile and says so only in its log.

**The console keymap has one copy, on the ESP.** The [ESP](../06-reference/glossary.md#esp) is the
EFI system partition, the small partition the firmware starts the machine from. The copy is there
for an encrypted disk. The disk passphrase is typed before any root is open, so the
[initramfs](../06-reference/glossary.md#initramfs), the small system that runs first at boot,
cannot read `/etc/keymap`. It loads the map named in `/boot/efi/EFI/kdos/keymap` instead (see
[Unlocking an encrypted root](../03-architecture/boot-and-init.md#unlocking-an-encrypted-root)).

The daemon keeps the copy in step:

- `SetVConsoleKeyboard`, and `SetX11Keyboard` with `convert`, write `/etc/keymap` and then the
  ESP's file. An empty keymap removes both.
- At start the daemon rewrites the ESP's file from `/etc/keymap` wherever the two differ or the
  file is missing.
- Both happen only where `/boot/efi/EFI/kdos` exists, so the live medium is left alone.
- The ESP file is written as `kdos-bootctl` writes the boot state: a temporary file, its `fsync`,
  the rename, then the file's `fsync` and a `syncfs`. (`fsync` and `syncfs` make the kernel put
  the data on the disk before the program carries on.)
- Failing to write it leaves the call succeeded, since `/etc/keymap` is the setting, and is
  logged.
- The daemon never reads the copy.

**A layout's console map comes from one table, measured key by key.** `convert` and the
installer take the console map for the first XKB layout and its variant from the same table in
`libkbase` (see [kb_keymap](../05-developer/c-libraries.md#console-keymaps)), so the map a layout
gets does not depend on which of them wrote it. The table is generated from a built tree: for each
layout and variant xkeyboard-config lists, it holds the kbd map that types the most of that
layout's characters on the same keys, the printable ASCII ones and the layout's own letters first.
German gives `de-latin1-nodeadkeys`, Turkish `trq`, Brazilian `br-abnt2`, Swiss French
`fr_CH-latin1`, Spanish `es-cp850`. A layout that is not Latin takes kbd's map of its own where there is
one (`ru`, `gr`, `il`), and `us` otherwise. A layout and variant the table does not hold, or a
map that is not installed, leaves the console as it was.

**The hardware clock is UTC.** The hardware clock is the battery-backed clock that keeps time
while the machine is off. The kernel reads it as UTC at boot and writes it back every eleven
minutes while chrony has the clock synchronised, so `LocalRTC` is false and `SetLocalRTC(true)` is
refused. A clock set by hand is not synchronised, so `SetTime` writes the hardware clock itself.

**Network time is chrony.** chrony is the program that sets the clock from the network.

- `CanNTP` is true when chrony's init script and `chronyd` are both installed.
- `SetNTP(true)` removes the marker (the `/etc/service.disabled/chrony` file of the table above)
  and runs `service start chrony`.
- `SetNTP(false)` puts it back and runs `service stop chrony`.
- On a machine without chrony, `SetNTP(true)` answers `NoNTPSupport` and `SetNTP(false)` succeeds,
  as systemd-timedated's does. The Date & Time page sends `SetNTP(false)` on every Apply when
  `CanNTP` is false, and refusing it would fail the whole Apply.

### Checking, then asking, then writing

Every method works in the order of this heading: it checks the value, then asks whether the caller
is allowed, then writes.

A method validates its arguments before polkit is asked, so a bad value is refused without a
password prompt. polkit answers before a single byte is written.

Every value is checked against a character set and, where the machine carries the list, against
the list:

- a zone must be a regular file in the zone tree that starts with the `TZif` magic, the four bytes
  a compiled time zone file begins with;
- a console keymap must be one of `kbd`'s keymaps;
- an XKB layout must be one of `xkeyboard-config`'s `rules/evdev.lst`.

A name that passes the character rule and names nothing is refused. A keymap nobody can load and a
layout no compositor can compile both fail silently later, at the login screen, where nobody can
type the way out.

Root is answered without asking polkit. Everyone else gets polkit's answer under systemd's own
action ids, because plasma-setup's rule and the Date & Time page name them. In the table, `yes`
means allowed without a password, and `auth_admin_keep` means allowed after an administrator's
password, which polkit then remembers for a short while:

| Action | Active local session |
|---|---|
| `org.freedesktop.timedate1.set-time` | `auth_admin_keep` |
| `org.freedesktop.timedate1.set-timezone` | `yes` |
| `org.freedesktop.timedate1.set-ntp` | `yes` |
| `org.freedesktop.timedate1.set-local-rtc` | `auth_admin_keep` |
| `org.freedesktop.locale1.set-locale` | `auth_admin_keep` |
| `org.freedesktop.locale1.set-keyboard` | `auth_admin_keep` |
| `org.freedesktop.hostname1.set-hostname`, `set-static-hostname`, `set-machine-info` | `auth_admin_keep` |
| `org.freedesktop.hostname1.get-product-uuid`, `get-hardware-serial` | `auth_admin_keep` |

`set-time` implies `set-timezone` and `set-ntp`. The Date & Time page authorises `set-time` before
it saves anything, whatever changed, so every Apply there asks for an administrator's password,
which then covers its three calls. The zone and network time pass with no password only from a
caller that asks for them alone, such as `kdos timezone` or plasma-setup.

The last two rows guard the values that identify the machine, which the kernel lets only root
read.

An interactive question may stay open for five minutes, after which the call is refused. No answer
from polkit is a refusal. `kdos timezone`, `hostname`, `locale` and `keymap` wait 310 seconds for
their answer, longer than the question can stay open, so the person reads that refusal and not a
timeout of their own.

The daemon runs three programs: `service`, `loadkeys` and `iw`. Each is run as an argument vector,
which is a program name and a list of arguments handed over directly, with no shell to interpret
them. That matters because every argument they are given came over a bus. The three are found
through `PATH` and skipped when missing.

### Encrypted DNS

`io.kdos.Dns1`, on `/io/kdos/Dns1`, decides who answers the machine's name lookups. System Settings'
[Encrypted DNS page](kdos-settings.md#encrypted-dns) is its face.

| Member | What it does |
|---|---|
| `Provider` | The property to read the choice from: empty for off, `automatic`, or a service's id. A change is signalled |
| `Unavailable` | Why it cannot be turned on: `proxy` when `dnscrypt-proxy` or the list of services is missing, `networkmanager` when that is missing or disabled, else empty |
| `ListProviders()` | The id, name and description of each service in `/usr/share/kdos/dns-providers` |
| `SetProvider(id, interactive)` | Changes the choice, after polkit's `io.kdos.dns.set` |

Turning it on takes these steps, and turning it off takes them back in reverse order:

1. Write `/etc/kdos/encrypted-dns.toml`, the proxy's configuration, and remove the marker
   `service disable encrypted-dns` leaves, which would keep the proxy down at the next boot.
2. `service restart encrypted-dns`, which starts `dnscrypt-proxy` on `127.0.0.54`.
3. Write `/etc/NetworkManager/conf.d/50-kdos-encrypted-dns.conf`, which gives NetworkManager's
   `dnsmasq` the proxy for every name no VPN, private domain or `.local` rule claims.
4. Ask NetworkManager to read its configuration again.

The order matters. Any other one leaves a moment when every lookup goes to an address nobody
answers. A step that fails puts back the service that was on, or off.

### Starting and testing it

`43_settingsd.sh` starts the daemon under `ksvc` after `polkitd` and before the display manager,
with `--restart-with dbus` and `--final-exit 3`, and waits for all four names. The daemon exits 3
when another process owns one of them.

A kernel left with no hostname, which is what `SetStaticHostname("")` and a missing
`/etc/hostname` produce, is given the default name (`DEFAULT_HOSTNAME=` in os-release, else
`kdos`) when the daemon starts.

For testing, three variables point the daemon at a scratch tree. `KDOS_SETTINGSD_ETC`,
`KDOS_SETTINGSD_SHARE` and `KDOS_SETTINGSD_SYS` replace `/etc`, `/usr/share` and `/sys`. The first
also keeps the daemon off the machine it runs on. With it set:

- the kernel's hostname, the clock and the hardware clock are left alone;
- the ESP's keymap copy is written only when `KDOS_SETTINGSD_ESP` names a scratch ESP directory.

`testing/selftest.sh` drives every method that way, over a private bus, against a polkit stand-in
in `testing/fixtures/settingsd/`.

## kdos-sysupdated

`kdos-sysupdated` is the bus face of a KDOS system update: it lets Discover, the software centre,
offer and install a new version of the operating system. A KDOS machine can have two copies of the
system, called [root slots](../06-reference/glossary.md#root-slot). An update is installed into
the slot that is not running, and the machine then starts from it as a
[trial boot](../06-reference/glossary.md#trial-boot).

The daemon has three jobs:

- **It serves `org.freedesktop.sysupdate1`.** Discover's stock SystemdSysupdate backend is how
  Plasma shows an operating-system update. This daemon serves the interface the way Discover 6.8.4
  calls it, so Discover drives a KDOS update with no patch.
- **It serves `io.kdos.Slots1`** for the System Versions page and the update notifier.
- **It is the root half of the boot confirmation** that keeps a new slot.

It does no update work itself. Every check, download, install and boot decision is a run of
`kdos update` or `kdos-bootctl`, executed with an argument vector. Both are found through the
daemon's `PATH`, and the daemon waits for them without blocking the bus.

Other pages cover the rest:

- What an update is, where it comes from and how the slots are chosen are in
  [Updating a machine](../03-architecture/packaging.md#updating-a-machine) and
  [A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection).
- How Discover drives it is in [Discover](discover.md#system-updates).

### What Discover calls

This table lists each bus call Discover makes and what the daemon answers. A "target" is the thing
being updated, and a "job" is one running update. AppStream is the standard format software
centres read to describe a piece of software.

| Call | Answers |
|---|---|
| `Peer.Ping` | Whether the backend is there at all |
| `Manager.ListTargets` | One target, `host`, at `/org/freedesktop/sysupdate1/target/host` |
| `Manager.ListJobs`, `ListAppStream` | The running job; the AppStream URL |
| `Target.GetAppStream` | `file:///run/kdos/sysupdate/io.kdos.system.metainfo.xml` |
| `Target.GetVersion` | The running version |
| `Target.CheckNew` | The version on offer, or empty for nothing. Discover calls it when it opens and on Refresh; it fetches the signed indexes at most once per `--refresh-after`, and the binhost index again when a stick was mounted or taken out, and downloads no package |
| `Target.List`, `Describe` | The installed and offered versions |
| `Target.Acquire("", 0)` | All the long work: `kdos update apply --acquire --mount --progress 3`. Its reply is a job path, whose `Progress` Discover watches |
| `Target.Install("", 0)` | The short arm: `kdos update apply --arm --mount --progress 3` |
| `Target.Vacuum` | `0`: the slots are the history, and nothing is vacuumed |
| `Job.Cancel` | Stops the running child |
| `Manager.JobRemoved` | Sent once, when a job this daemon replied with ends |

The notes below explain the calls that do more than the table can say.

**Acquire answers only after `kdos update` has said `verified` or `refused`.** The reason is how
Discover shows a failure:

- Discover shows a failed *call's* message in the details of its "Update Issue" sheet, leaving
  nothing pending. (The `discover` port's `sysupdate-errors.patch` offers a restart only after
  `Install` succeeds.)
- It shows a failed *job* as nothing more than "failed".

So everything that can refuse an update is learned before the reply:

- a release index, binhost index or image manifest that no trusted key signed;
- a file the release index does not name;
- a package the binhost does not cover;
- a slot that cannot be mounted.

(The [release index](../06-reference/glossary.md#release-index) is the signed list of the files
an update may download, and the [binhost](../06-reference/glossary.md#binhost) is a directory of
prebuilt packages with a signed index.) Only an update that can go ahead becomes a job. A slot
an earlier update left incomplete is checked with `kpkg check` before that answer, since the
packages it finds damaged are among what the binhost must cover, so `Acquire` on such a slot can
answer after D-Bus's default 25 seconds; see
[Known gaps](../06-reference/known-gaps.md#acquire-on-a-slot-left-incomplete-can-answer-after-d-buss-default-timeout).

`JobRemoved` is sent only for a job this daemon replied with, because Discover ends whatever
transaction it is waiting on at the first one it sees.

**Which version, and when a call is refused.** `Acquire` and `Install` take `""`, the offered
version, which is what Discover sends, or that version by name. Any other version answers that it
is not available.

Only one job runs at a time. A call during the hourly check is refused until the check finishes,
because the fetch holds the update lock the apply would take.

Every one of these is checked again once polkit has answered, since an administrator's prompt can
stay open for minutes. A call whose version is not the one offered or acquired at that moment is
refused, and nothing other than the version that was authorised is installed.

**A trial boot is offered nothing.** While this boot is the trial of the other slot, the slot an
update would fill is the confirmed way back. So `CheckNew` answers empty and `Acquire` is refused
until the trial is confirmed or rolled back.

**A machine with no second root slot is offered no system update.** That is a single-root install
or the live medium. What it gets is this:

- Its `CheckNew` runs `kdos update fetch --binhost-only` as root, at most once per
  `--refresh-after`. That fetches the signed binhost index of the release the tree in place is
  into `/var/lib/kdos/binhost`. The tree is the ports tree, the recipes a release's packages are
  built from.
- `CheckNew` answers empty when that ends, so Discover reports the system up to date. A session
  with no terminal still gets the prebuilt programs and the group sizes Make It Yours shows.
- The time of the last such fetch is the `binhost` line of `/var/lib/kdos/update.state`. A line
  whose code is `no-network` or `fetch-failed` counts as no fetch, so the next `CheckNew` after
  connecting tries again at once.
- Such a machine never runs `kdos update check --fetch`.
- Its `Acquire` and `Install` are refused before any busy check, even while that fetch runs, so
  the reply never says to try again. On a single-root install the reply names `kdos update apply`,
  which updates it in place at a shell. On the live medium it says that nothing installed there
  survives a restart and that KDOS is to be installed.
- The AppStream file names the live medium as the live session.

**The update document belongs to the root that wrote it.** The update document is
`/var/lib/kdos/update.json`, the file that records what is installed and what is on offer. On a
machine with slots, `CheckNew` reads it.

At most once an hour (`--refresh-after`) `CheckNew` also runs `kdos update check --fetch`. That
fetches the signed tree and release index and, through that index, the binhost index and the slot
image manifest, so what it offers is only what the index named. The hour is judged by the `fetch`
line of `/var/lib/kdos/update.state`. A `no-network` code there counts as no fetch, so the next
`CheckNew` after connecting tries again at once. A `fetch-failed` keeps its time.

A stick or disk can carry the release's packages, so one that comes or goes is not held for the
hour. `CheckNew` compares the mounts under `/run/media`, `/media` and `/mnt` with those at its last
fetch. When they differ it runs `kdos update fetch --binhost-only`, once per change, on a machine
with slots as on one without. The fetch finds the
[offline media](../03-architecture/packaging.md#the-offline-media); the daemon reads nothing on the
stick itself.

The document is kept in each slot, so the first boot of a slot, or the boot a rollback returns to,
finds one written before that root was what it is now. Two rules deal with that:

- A document whose `installed` is not the running version offers nothing.
- The daemon rewrites it at start with `kdos update check --out`, which downloads nothing.

The daemon watches `/var/lib/kdos` and regenerates the AppStream file whenever the document
changes, so a check typed at a shell reaches Discover too.

**The AppStream file lives on `/run`.** `/run/kdos/sysupdate/io.kdos.system.metainfo.xml` is what
Discover shows for the update. It carries:

- The release notes, converted from the Markdown subset `ports/RELEASE` is written in into
  AppStream's description markup: a `#` heading becomes a paragraph of its text, a run of `- `
  items one list, and backticks are dropped, since Discover shows a paragraph's text as it is.
- In its text, whether the update is the signed system image or the release's packages (the
  document's `lane`), the signer's fingerprint, the packages it changes and the size still to
  fetch.
- An artifact for the offered release whose download size is that size, which the `discover`
  port's `sysupdate-size.patch` reads for the Updates list.
- `<project_license>MIT</project_license>` beside its `CC0-1.0` metadata licence, which More
  Info's Licenses field shows through the `discover` port's `sysupdate-licenses.patch`.

The size reads "to copy" when the offered lane's origin is a directory or a `file://` URL, and "to
download" otherwise. The origin is where `kdos update` fetches the bytes from. It is the
document's `image` field for the image lane and its `binhost` field for the packages. Those come
from `update.conf`'s `image =` and `binhost =` lines, `$KDOS_UPDATE_IMAGE` and
`$KDOS_UPDATE_BINHOST`, else the release's https defaults. The tree's `channel` does not decide
it.

The copy in `/usr/share/kdos/update/` is the fallback that names the system and offers nothing.

### io.kdos.Slots1

`io.kdos.Slots1` is the daemon's bus interface for the root slots. The System Versions page and
`kdos-notice` read the slots through it. Its contract is the page's own `io.kdos.Slots1.xml`:

| Kind | Members |
|---|---|
| Properties | `Configured`, `Live` (the live medium, from `kdos-bootctl status --json`), `RunningSlot`, `ActiveSlot`, `TrySlot`, `TryAttempts`, `TryBootNext`, `Channel`, `InstallRoute`, `BuildDeps`, `State` |
| Methods | `ListSlots`, `Try`, `CancelTry`, `SetChannel`, `SetInstallRoute`, `Bless` |
| Signal | `SlotsChanged` |

**Slot states.** Each `ListSlots` entry's `state` is the first of `trial`, `visiting`,
`incomplete`, `failed`, `abandoned`, `confirmed`, `installed` and `empty` that holds. `visiting`
and `abandoned` are `kdos-bootctl status --json`'s own words for the slot:

- `visiting` is one boot of a root picked at the boot menu;
- `abandoned` is a trial set aside there, which is not a failure.

The entry carries the booleans `failed`, `abandoned` and `incomplete` beside its `state`.

**The install route.** `InstallRoute` and `BuildDeps` are the `install =` and `build-deps =` lines
of `/etc/kdos/update.conf`. The first is the route
[`kdos update install`](kdos-command.md#install-routes-and-groups) takes when no flag names one.
The second is the route of what a source install lacks. Each is `prebuilt` or `source`, and
`prebuilt` when the line is absent or holds anything else, which is what `kdos update` does with
it.

`SetInstallRoute(ss install, deps)` writes both lines, every other line of the file kept as it
was, and answers `InvalidArgs` for any word but those two. `PropertiesChanged` announces both
properties.

**The channel.** `SetChannel(s)` writes the `tree =` line of `update.conf`, or removes it for
`""`. It takes an absolute directory, an `https://` URL or a `file:///` URL. Anything else,
`http://` among them, is answered with `InvalidArgs` "not an update channel: <value>" and nothing
is written, because `kdos update` fetches with curl's `--proto =https,file`. The channel names
where the tree comes from. The binhost and the image keep their own lines.

### Confirming a boot

After an update, the new slot is on trial. The daemon confirms it, which KDOS calls a
[bless](../06-reference/glossary.md#bless), once the machine has shown that it starts properly. A
slot that is not confirmed is rolled back.

A slot is confirmed only when two marks exist, tested together, both root's regular files in
`/run/kdos/bless/`:

| Mark | Written when |
|---|---|
| `userspace` | The end of `rcS`: every service started |
| `graphical` | A Plasma session answered for a minute (`Bless`, which `kdos-notice --bless` calls), or the login greeter stayed up for a minute on a machine SDDM does not log in automatically |

Then the daemon runs `kdos-bootctl mark-good`, once per boot, and writes `/run/kdos/bless/confirmed`
after it succeeds. Either mark alone confirms nothing: a system whose services all start but whose
desktop crashes is the failure a trial exists to catch. At the first boot of a root that it
confirms, `mark-good` also searches every ESP for [other systems'
loaders](../03-architecture/boot-and-init.md#other-systems-loaders), mounting each other ESP
read-only, so that one run takes longer and the daemon waits for it.

**Every `kdos-bootctl` run is waited for, and the wait has a limit.** `status`, `try`,
`cancel` and `mark-good` read or write a few files on the ESP, and the daemon answers no call
while one runs. One still running after `--sync-limit` seconds (20, under the 25 seconds a D-Bus
caller waits by default) is killed with every process it started, and the daemon logs `kdos-bootctl
<command> did not finish within 20 seconds: killed`. A killed `mark-good` leaves the boot
unconfirmed and is tried again half a minute later, and a method whose run was killed is refused
with the same words. A run stuck inside the kernel, on a disk that does not answer, outlives the
kill; until it ends, another run of the same command is refused at once rather than stalling on
the same disk.

**When the greeter counts.** The [greeter](../06-reference/glossary.md#greeter) is the login
screen. It counts only on a machine with no automatic login, and only before a graphical user
session has existed this boot. A greeter that came back after the session crashed would otherwise
confirm the slot that crashed it. A console login, an elogind session of type `tty` on a text or
serial terminal, is not one: the greeter still confirms the boot after it.

**Every interval is on the boot clock.** The greeter's minute, the half-minute between tries of
`mark-good`, the boot state's reread and the `--tick` poll are timed on `CLOCK_BOOTTIME`. On the
wall clock, a step back after the greeter appeared would hold the mark off until the clock caught
up, and a shutdown at the greeter would then roll the trial back. Only `--refresh-after` reads the
wall clock, since the last fetch's time is kept across boots in `update.state`; a fetch recorded
ahead of the clock counts as none.

On such a machine the greeter is the graphical check, so a desktop that fails only after a login
is not caught. Waiting for a session instead would roll a good release back whenever its one trial
boot is left at the login screen. The way back from such a desktop is Start This Version Next Time
on the other slot, in System Versions.

**How the greeter is recognised.** The daemon looks for an `sddm-greeter` and a `kwin_wayland`
both running as SDDM's account, `sddm`, by the uid `/etc/passwd` gives it. The names alone are not
enough, since any account can start two processes called that.

**A machine with no display manager.** A machine whose `inittab` starts no display manager has no
graphical half to wait for, and the first mark is enough there.

### Who may call it

Root is answered without asking polkit, and the bus policy lets only root own the two names.
Everyone else gets polkit's answer for the action in the first column. `yes` means allowed without
a password and `no` means refused. `auth_admin` asks for an administrator's password every time,
and `auth_admin_keep` asks once and remembers the answer for a short while.

| Action | Methods | Active local session | Inactive and any other |
|---|---|---|---|
| `org.freedesktop.sysupdate1.check` | `CheckNew` | `yes` | `auth_admin` |
| `org.freedesktop.sysupdate1.update` | `Acquire`, `Install`, `Cancel` | `auth_admin_keep` | `auth_admin` |
| `org.freedesktop.sysupdate1.update-to-version` | `Acquire` and `Install` naming a version | `auth_admin` | `auth_admin` |
| `io.kdos.slots.try` | `Try`, `CancelTry` | `auth_admin_keep` | `auth_admin` |
| `io.kdos.slots.channel` | `SetChannel` | `auth_admin_keep` | `auth_admin` |
| `io.kdos.slots.install-route` | `SetInstallRoute` | `auth_admin_keep` | `auth_admin` |
| `io.kdos.slots.bless` | `Bless`, never interactive | `yes` | `no` |

**A refused `CheckNew` is not an error.** polkit may not allow a `CheckNew`: it may deny it, or
answer with a challenge nobody takes up. The call is then answered from the update document, with
no fetch. If a check is already running, the answer waits until that check has rewritten the
document, as an allowed caller's answer does.

The reason is that the offer is the document's, which every account reads, so the action guards
only the network fetch. An error would put an "Update Issue" sheet in Discover in front of a
caller outside the active session, such as a program started from the live medium's console. A
quiet answer loses that caller nothing.

Every other method's refusal is the call's error.

### Running and testing it

The daemon takes these options. In normal use the init script starts it and you pass none of them:

```text
kdos-sysupdated [--session] [--root DIR] [--proc DIR]
                [--bless-after SECONDS] [--tick SECONDS] [--refresh-after SECONDS]
                [--sync-limit SECONDS]
```

| Option | Default | Effect |
|---|---|---|
| `--session` | off | Serve the session bus, which is where Discover looks with `DISCOVER_TEST_SYSUPDATE=1` |
| `--root DIR` | `/` | Read and write every file under a fixture root |
| `--proc DIR` | `/proc` | Read processes from another tree |
| `--bless-after` | 60 | Seconds the greeter must stay up to earn the graphical mark |
| `--tick` | 5 | Seconds between checks of the boot state |
| `--refresh-after` | 3600 | Seconds between fetches by `CheckNew` (the tree and indexes, or the binhost index alone on a machine with no second slot). A stick mounted or taken out has the binhost index fetched sooner; `0` never fetches |
| `--sync-limit` | 20 | Seconds a `kdos-bootctl` run may take before it is killed and counted as failed |

`--session --root` together is how the whole flow runs without root. Without `--session` the
daemon refuses to start unless it is root.

Its exit status says why it stopped:

- 1 when its bus goes away, for the supervisor to restart it on the new bus;
- 2 on bad usage;
- 3 when another process owns one of its names.

`SIGHUP` rereads every file it serves from. The children's standard error is the daemon's, so a
failed update is read line by line in syslog under `kdos-sysupdated`.

`46_sysupdated.sh` starts it under `ksvc` with `--restart-with dbus` and `--final-exit 3` and waits
for `org.freedesktop.sysupdate1`.

The interface is tested against Discover's own XML. `tests/org.freedesktop.sysupdate1.xml` beside
the source is discover-6.8.4's, byte for byte. `testing/selftest.sh` diffs the daemon's
introspection against it and against the Slots1 contract. The bless is tested with the wall clock
stepped back 5.5 hours while the greeter's minute runs: `testing/fixtures/sysupdated/clockstep.c`
is a preload that moves the daemon's wall clock alone, as chrony's step does.

## kdos-mdnsd

`kdos-mdnsd` lets programs find other machines on the local network by names such as
`<host>.local`. It answers DNS questions about `.local` host names from Avahi, the program that
finds those machines using multicast DNS. With it, `ping`, `ssh`, a browser, `getent hosts` and
CUPS resolve `<host>.local`.

The daemon is needed because of [musl](../06-reference/glossary.md#musl), the C library KDOS
uses. Programs look a name up by calling `getaddrinfo()`. Where a C library has NSS, the Name
Service Switch, an `nss-mdns` module hooks into that function and answers `.local` names. musl
has no NSS for such a module to hook into.

A lookup travels like this:

1. Every host lookup goes to `/etc/resolv.conf`'s `127.0.0.1`, NetworkManager's dnsmasq. dnsmasq
   is a small DNS server.
2. `/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf` (`server=/local/127.0.0.1#5380`) forwards the
   `local` domain to this daemon on UDP `127.0.0.1:5380`.
3. For each question the daemon opens Avahi's simple-protocol socket, `/run/avahi-daemon/socket`,
   and sends `RESOLVE-HOSTNAME-IPV4 <name>` or `RESOLVE-HOSTNAME-IPV6 <name>`.

What it answers depends on the question and on what Avahi says:

| Question | Answer |
|---|---|
| `A` or `AAAA` for a name ending in `.local`, Avahi answers `+ <if> <proto> <name> <address>` | One record with that address, TTL 10 seconds |
| The same, Avahi answers `-`, says nothing for three seconds, or gives an IPv6 link-local address | `NOERROR`, no answer, and an SOA for `local` whose minimum is 10 seconds, which dnsmasq caches |
| Any other type under `.local` | The same empty answer |
| A name outside `.local`, the bare `local`, or a name holding a byte other than a letter, digit, `-`, `_` or UTF-8 | `REFUSED` |
| A truncated question, a compression pointer that does not point back before the last one followed, more than one question | `FORMERR` |
| Avahi's socket cannot be reached, Avahi ends the connection before a reply line, or 48 clients' questions are already open (under Avahi's own limit of 50 simple-protocol clients, past which it closes the connection) | `SERVFAIL`, which dnsmasq does not cache |
| A packet shorter than a header, or a response | Nothing |

In the table, `A` is a question for an IPv4 address and `AAAA` for an IPv6 one. The two are
called address families below. A TTL is how long the asker may keep an answer, and an SOA record
tells it how long to keep a miss. The rules behind the answers are these:

- **A miss is never `NXDOMAIN`**, the DNS answer for "no such name". musl's `getaddrinfo()` asks
  `A` and `AAAA` together and fails the whole lookup on an `NXDOMAIN` to either, so an IPv4-only
  host would resolve to nothing.
- **The second family waits less.** Once one family has answered, the other family's question for
  the same name gets half a second more rather than the rest of its three, because Avahi already
  holds every address record the responder sent.
- **Answers are remembered briefly.** A question for one family also asks Avahi for the other,
  with no client waiting on it, and the last 48 answers and misses are kept for ten seconds. A
  later question for a name and family in that table is answered at once, and one whose family is
  still being asked joins that question. musl's `getent hosts` asks `AAAA` and only after its miss
  `A`, so a name nothing answers fails in one three-second wait, not two.
- **The extra question never costs a client.** The other family's question takes one of the 48
  slots, is not asked when none is free, and is closed to free its slot for a client's question
  that finds none, so it never costs a client a `SERVFAIL`.
- **An IPv6 link-local address is left out** because a DNS record cannot carry the interface it
  belongs to.
- **One slow name delays no other.** Each question has its own non-blocking connection to Avahi,
  and `poll()` waits on all of them, so a name that never answers delays no other.

**It does not keep root.** It is the one daemon here that does not. `45_mdns.sh` starts it, it
binds the port and then becomes `nobody` (no supplementary groups, `no_new_privs`) before it reads
a packet, and it refuses to run if it can still become root. It links `libkbase` alone and has no
socket in `/run`, no bus name and no client.

**How it is started.** `45_mdns.sh` sorts after `45_avahi.sh`, starts it under `ksvc` with
`--restart-with avahi-daemon`, and skips it when `avahi-daemon` is not installed or
`/etc/service.disabled/avahi` exists.

A machine whose network is run by `30_network`'s dhcpcd has no dnsmasq to forward to it. See
[Known gaps](../06-reference/known-gaps.md#local-names-resolve-only-through-networkmanagers-dnsmasq).

The daemon runs in two forms. The first is the service, and the second answers one recorded
packet for testing:

```text
kdos-mdnsd [--port N] [--socket PATH] [--user NAME]
kdos-mdnsd --answer QUERY-FILE AVAHI-REPLY
```

The options of the service form:

- `--port 0` takes a port the kernel picks and prints it on the first line.
- `--socket` asks another Avahi socket.
- `--user` names the account to become, and only root becomes one.

`--answer` runs one DNS packet from a file through the parser and the answer builder against a
recorded Avahi reply line (empty for none). It writes the response packet to standard output, and
exits 3 for a packet that gets no answer.

`testing/selftest.sh` drives both through `testing/fixtures/mdnsd/drive.py`:

- good `A` and `AAAA` questions, misses, refusals, truncated packets and compression loops through
  `--answer`;
- the daemon against a fake Avahi with one name that never answers beside one that does.

## kdos-boxsock

`kdos-boxsock` makes sure the desktop always knows which box a window came from. A
[box](../06-reference/glossary.md#box) is the container a boxed application runs in. Wayland is
the protocol applications use to show windows, and they reach the compositor, the program that
draws the screen (on KDOS, [KWin](../06-reference/glossary.md#kwin)), through a socket.
`kdos-boxsock` gives each box launcher a Wayland socket of its own that KWin tags.

It is not a root daemon and has no socket in `/run`. It is installed in `/usr/bin` and runs as the
desktop user, one process per box launcher. `kdos-appbox` runs it on every launch. The box's side
of it is in [kdos-appbox](kdos-appbox.md#the-launch-path).

```sh
kdos-boxsock [-s confined|tagged] <box> [<launcher-id>]
```

It first reads its arguments:

- **The box name** is 1 to 63 characters from `[A-Za-z0-9._-]`, the first a letter or a digit.
  This is libkbase's `kb_name_ok`, the rule `kdos-appbox` creates a box under, so an option is
  never taken for a name.
- **The launcher id** is one of three things, and defaults to the box:
  - the box itself;
  - the box plus one more component (one launcher of a box with several, `<box>.<stem>`);
  - the box less its last component (a throwaway box, `<launcher-id>.tw<n>`, whose windows are its
    application's).
- **`-s`** is `confined` unless given.
- **`-h` or `--help`** alone prints the usage on standard output and exits 0.
- **Bad usage** (a word starting with `-` other than `-s`, a state that is neither, too few or too
  many words) prints the usage on standard error and exits 2, the convention of every KDOS
  program.
- **A malformed name** is a refusal like the others below:
  `error bad box name: 1 to 63 characters from [A-Za-z0-9._-], the first a letter or a digit`, and
  exit 1.

What it does:

1. Checks the box name by the rule above.
2. Checks that the box's private runtime directory, `$XDG_RUNTIME_DIR/kdos/box/<box>`, exists and is
   this user's alone. `kdos-appbox` makes it. A box sees it as its whole `/run/user/<uid>`, so a
   socket bound anywhere else is one the box cannot reach.
3. Takes a lock on `$XDG_RUNTIME_DIR/kdos/box/.<box>.wl[.<stem>]@<display>.lock`, beside the private
   directory and not inside it, so nothing in the box can take it. The holder writes its pid and its
   engine into the lock. A second run for the same socket prints the holder's path when the holder
   serves the same state, or stops the holder and takes over when it serves the other one.
4. Binds `wl[.<stem>]@<display>` in the private directory, mode 0700, so only this user can
   connect.
5. Hands it to KWin through the Wayland security-context protocol
   ([security-context-v1](../06-reference/glossary.md#security-context-v1)), with a tag of three
   parts:
   - the engine, `io.kdos.appbox+private` for a confined box or `io.kdos.appbox+tagged` for one
     with a way past the tag;
   - the launcher id as the application id;
   - the box as the instance id.
6. Prints `ready <path>` on standard output, or `error <reason>` when it cannot tag, and closes
   standard output so its caller reads to end of file. It then stays alive holding the descriptor
   that keeps the tag valid. When the compositor exits, it removes the socket and exits too.

Every client that connects on that socket is tagged by KWin itself. The client never sees the tag,
so it cannot forge, choose or drop it. What the tag carries is read in three places:

- **The application id is the launcher id.** KWin replaces a tagged window's app id with the
  context's unless the window's own starts with it, and sets the window's class and desktop file
  name from the result. The launcher id is the file name of the launcher `genlaunchers` wrote, so
  the window shows that launcher's icon, lights its pinned task and matches its box's window rule.
- **The instance id is the box.** KWin's sandbox policy reads that box's `grant` key from
  `~/.config/kdos/boxes/<box>.conf`, and the window decoration's badge names it.
- **The engine is the confinement state.** `kdos-appbox` decides which boundary held for the box
  and the decoration shows it. An engine is fixed when a context is committed, so a holder serving
  one state is replaced by a run asking for the other, and the replacement is what the next client
  connects through.

**Where `<display>` comes from.** `<display>` is taken from `$WAYLAND_DISPLAY`: its last path
component, reduced to `[A-Za-z0-9._-]` and cut to twelve characters, or `session` when nothing is
left. It is in the path because the listener belongs to the compositor this process connected to.
A path keyed on the box alone would send a later launch through a compositor that may already be
gone. `kdos-appbox` derives the same path from the same variables, so the two agree with nothing
passed between them.

**A compositor that cannot tag.** If the compositor does not offer the security-context protocol,
`kdos-boxsock` answers `error the compositor has no security-context-v1` rather than bind an
untagged socket, and `kdos-appbox` refuses to start the box with that line as the reason. An
untagged socket would be indistinguishable from the compositor's own.

It is a separate program for two reasons:

- The launcher replaces itself with the container command, so it cannot hold anything for the box's
  lifetime, and the tag lasts exactly as long as the descriptor stays open. Something has to
  outlive the launch.
- `kdos-appbox` links only `libkbase`, `libktui`, `libkcolor` and `libkxdg`, none of which speaks
  Wayland. Speaking Wayland would add a client library and generated protocol code to a program
  whose short dependency list is a deliberate property.

The port is `src/system/kdos-boxsock`, built in the `42_graphics` phase with `libwayland-client`
and libkbase's sources compiled in.

## The other services ksvc runs

KDOS's own daemons are not the only root services on the machine. The ones in this table come
from upstream ports, and KDOS starts each from `/etc/init.d` under `supervise` like its own
daemons.

None of them is started by D-Bus activation, because each port ships no activation file. A caller
that came before the name was owned is refused. It is not handed a second, unsupervised copy that
would then hold the name the supervised one needs.

| Init script | Service | What it is for |
|---|---|---|
| `40_elogind.sh` | `elogind` | `org.freedesktop.login1`: every login registers here, KWin takes the seat through it, polkit asks it who is at the machine, and Plasma's Shut Down, Restart and Suspend are its calls. Configured by `/etc/elogind/logind.conf.d/50-kdos.conf` and `sleep.conf.d/50-kdos.conf`. Run with `SYSTEMD_REBOOT_TO_BOOT_LOADER_ENTRY=1`, so login1's `RebootToBootLoaderEntry` is the file `kdos-bootctl try` writes, `/run/systemd/reboot-to-boot-loader-entry`, and the logout screen can name the slot a restart boots |
| `41_polkitd.sh` | `polkitd` | The authorisation every bus daemon here asks. What KDOS adds to the defaults is `/etc/polkit-1/rules.d/50-kdos.rules` |
| `44_accounts.sh` | `accounts-daemon` | `org.freedesktop.Accounts`: the Users page, plasma-setup's first account, and the avatar the login screen shows |
| `48_iio-sensor-proxy.sh` | `iio-sensor-proxy` | `net.hadess.SensorProxy`, for screen rotation and ambient-light brightness. Started only where udev tagged a sensor it can drive |
| `55_tlp.sh` | `tlp` | Not supervised: it applies TLP's settings at boot and exits |
| `56_tlppd.sh` | `tlp-pd` | Power profiles for PowerDevil and the battery applet, as `org.freedesktop.UPower.PowerProfiles` and `net.hadess.PowerProfiles`; each switch runs `tlp power-saver\|balanced\|performance` |
| `65_turnstiled.sh` | `turnstiled` | Every login's runtime directory and every user's services under `ksvc`; the greeter cannot start without it |
| `85_crond.sh` | `crond` | Users' crontabs, from cronie. The system's own scheduled jobs are snooze's timers, and cronie reads no `/etc/crontab` |

`elogind`, `accounts-daemon`, `iio-sensor-proxy` and `tlp-pd` are restarted with the system bus
(`--restart-with dbus`). How each fits into the boot and the session is in
[Boot and init](../03-architecture/boot-and-init.md) and [The session](../03-architecture/session.md).

## utmpd and wtmpd

Login records are what commands such as `who` and `last` read: who is logged in, and who has
logged in before. Two services keep the login records musl cannot. They are not KDOS's own and
they do not run as root:

- `utmpd` holds who is logged in now.
- `wtmpd` appends the history to `/var/log/wtmp`.

Both come from the `utmps` port. Each is run as `utmps-utmpd` or `utmps-wtmpd` behind
`s6-ipcserver` (from `s6`) as the `utmp` account. `06_utmps.sh` starts both under `ksvc` with the
supervised names `utmpd` and `wtmpd`.

The service name for `service` and `/etc/service.disabled` is `utmps`. Disabling it leaves `who`,
`w`, `users` and `last` with nothing to report.

What each socket and file holds, who may write to them and why every reader is built against utmps
is in [Login records](../03-architecture/boot-and-init.md#login-records).

## Adding a root daemon

This section is for a contributor writing a new root daemon. It lists the rules the daemons in
this chapter follow, and then says where a new daemon's files go.

A new daemon should meet all of these. Where an existing one does not, the exception is stated in
its section. The standing exception is rule 8: `kdos-powerd` finds `kdos-bootctl` through `PATH`,
`kdos-settingsd` finds `service`, `loadkeys` and `iw`, and `kdos-sysupdated` finds `kdos` and
`kdos-bootctl`.

1. It runs in the foreground and is started by an `/etc/init.d` script through `supervise`, with no
   D-Bus activation file.
2. Its script skips with a printed reason, before supervision, when the machine cannot support it.
3. It owns exactly one socket in `/run`, mode 0666, or its names on the system bus with a bus
   policy that lets only root own them. It refuses to serve its real socket or the system bus
   unless it is root (or, like `kdos-energyd`, cannot start at all without root's access).
4. A socket authorises on the caller's credentials, root and `wheel`, by calling
   `kb_uid_allowed()`, never a copy of that test, and answers `err not permitted` otherwise. What
   it admits beyond that comes from elogind or polkit, never from a group. A bus method asks
   polkit about the caller's bus name, asynchronously, under an action id with its own `.policy`
   file.
5. No verb takes a path. Identifiers come from a list the daemon published.
6. A connection that never speaks, and a polkit prompt nobody answers, cannot stall anything the
   daemon does on a timer, a trigger or the bus.
7. It has a `--fixture` mode that decides and prints without acting, or, like `kdos-powerd`,
   `kdos-settingsd` and `kdos-sysupdated`, a way to run its rules against a scratch tree.
8. Every program it runs is named by absolute path and executed through an argument vector, never a
   shell.
9. It links only libraries whose every line you are willing to run as root, and no toolkit. Today
   that is `libkbase`, `libkcolor`, `libkproc` and `basu`, and for `kdos-packd` `libksig`,
   `libkpkg` and `libkpack`, which verify and read packs.
10. Its refusals are documented in this chapter, including the ones that look like limitations.

Where the pieces go is fixed as well:

- **The source and its recipe** (`kpkgbuild` and `build.sh`, the two files that tell the build how
  to make the package) are `src/daemons/<name>/`. That area holds the six root daemons above and
  `kdos-mdnsd`. (`kdos-boxsock` is a session program, under `src/system/`.)
- **The port** is named under the `src-daemons` heading of
  `script/phases/50_desktop/packages.txt`, the only phase whose `PORT_REPO` includes
  `src/daemons`.
- **The init script** is `fs/etc/init.d/<NN>_<service>.sh`. Its number places it after everything
  it needs, since `rcS` starts the scripts in numeric order.

The six here are 43, 46, 55, 56, 57 and 59: the bus daemons after `polkitd` (41), the others after
the network. `kdos-mdnsd` is 45, after Avahi.

## See also

- [How KDOS differs](../01-philosophy/how-kdos-differs.md#init-and-service-supervision): the init
  and supervision these daemons run under, set against other distributions
- [Architecture overview](../03-architecture/overview.md): where these daemons sit in the running
  system
- [Boot and init](../03-architecture/boot-and-init.md): how `rcS` starts them and `rcK` stops them
- [The security model](../03-architecture/security-model.md): the authorisation argument in full
- [Packaging](../03-architecture/packaging.md#updating-a-machine): what a system update is, which
  `kdos-sysupdated` drives
- [Packs and boxes](../03-architecture/packs-and-boxes.md): what the pack daemon implements
- [Discover](discover.md#system-updates): the system updates `kdos-sysupdated` serves
- [KDOS's settings pages](kdos-settings.md): the Firewall page over `io.kdos.Power1`, and the
  pages `kdos-settingsd` answers
- [kdos-appbox](kdos-appbox.md): the pack daemon's client and the launcher that starts
  `kdos-boxsock`
- [kinstall](kinstall.md): which groups the installed account ends up in
- [How KDOS is built](../05-developer/how-kdos-is-built.md#the-desktop-50_desktop): the build
  phase that compiles every daemon here
- [The ports catalogue](../06-reference/ports-catalogue.md#srcdaemons): the daemon ports and
  their versions
- [Filesystem and IPC](../06-reference/filesystem-and-ipc.md): every socket, bus name and verb in
  full
- [Glossary](../06-reference/glossary.md): box, graft, pack and the other terms used here

<!-- book-nav -->
---

*Part IV — Programs, chapter 26.* Previous: [25. kdos-appbox](kdos-appbox.md) · [Contents](../README.md) · Next: [27. kinstall](kinstall.md)
