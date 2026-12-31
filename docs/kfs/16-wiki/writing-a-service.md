# Writing a service

A service is a program that starts when the machine boots and is started again if it dies. Such a
program is usually a daemon: one that runs in the background, with no window, for as long as the
machine is up. This page shows you how to write a service of your own. It is for an administrator
who wants a program to run this way on one machine, and for a developer adding a service to KDOS.

KDOS has no systemd units. A service is a script in [`/etc/init.d`]{.idx} instead, and three
programs work with it:

- `rcS`, the boot sequence, starts the script at boot.
- The `service` command manages it afterwards.
- `ksvc`, the supervisor, keeps the script's daemon alive. To supervise a daemon is to watch it
  and start it again when it stops.

The page covers the two places such a script can live. On one running machine, you write it into
`/etc/init.d` by hand. In the KDOS tree, it goes into `fs/etc/init.d/` when it belongs to the base
system, or into a port's `build.sh` when it belongs to that port's package. (A
[port](../../kdos/06-reference/glossary.md#port) is the directory of files that describes how one
piece of software is built.)

Managing a service once it exists is on [Services](services.md).

## Installation

Nothing extra is needed. Both parts a service script relies on are already installed:

- The [supervisor]{.idx term="supervisor (ksvc)"} is `ksvc`, from [kdos-tools](#port-kdos-tools).
- `/etc/init.d/service_helper`, from the base filesystem, gives a script the functions it calls.

A daemon from a package you build yourself is installed with `kpkg` like any other port; see
[kpkg](kpkg.md) and [Anatomy of a kpkg install](../04-chroot/kpkg-install.md).

A script added by hand to a running installed system belongs to no package. This has two effects:
`kdos why` reports that no package owns it, and no package upgrade replaces or removes it.

On the live medium, a script added by hand is kept only when a persistence store exists
(`kdos persist`).

## Configuration

### The contract

`rcS`, `rcK` (the script that stops the services at shutdown) and `service` agree on what a
service script is, so a script of yours has to follow the same rules. The table lists each rule,
the program that enforces it, and what happens when the rule is broken. Each rule below is read
from the code that enforces it:

| Rule | Enforced by | When broken |
|:--|:--|:--|
| The file is `/etc/init.d/NN_<name>.sh`: two digits, an underscore, the name, `.sh` | `rcS`, `rcK`, `ksvc` | The script is never run and `service` does not find it |
| The file is executable | `rcS`, `rcK`, `service list` | The script is skipped without a word, and `service start` fails without a message |
| It takes `start`, `stop` and `status`, and prints a usage line and exits 1 for anything else | the shipped scripts; `service` passes the verb through | `service` commands do nothing useful |
| `start` exits 0 when it started the service or deliberately skipped it, non-zero only on a failure | `rcS` | The splash marks the stage failed and shows the last six lines of output |
| A skip prints `[SKIP] <name>: <reason>` and exits 0 | the shipped scripts | The boot log says nothing about why the service is down |
| A daemon runs in the foreground under `supervise` | `ksvc` | The supervisor sees the parent exit as soon as the daemon forks, and starts it again every five seconds |
| `start` returns once the daemon is launched, or, for a daemon that owns a bus name, once it holds the name (`wait_bus_name`, at most ten seconds) | `rcS`, which waits for each script | The boot stops at that stage |
| The `<name>` passed to `supervise` is letters, digits, `_`, `-` and `.`, at most 64 characters | `ksvc` | `ksvc` refuses it: `bad service name` |

The table uses two terms. An exit status is the number a program hands back when it ends; 0 means
success. A daemon runs in the foreground when the process that was started stays the daemon. Many
daemons fork instead: the program starts a copy of itself to carry on in the background, and the
process that was started exits.

`NN` places the script in the boot order, because `rcS` runs the scripts in numeric order. Pick a
number above every script whose service yours needs:

- above `22_syslog` to log through syslog, the system's logging service, from the first line;
- above `30_network` and `42_networkmanager` for the network;
- above `40_dbus` for the system bus, the machine-wide message bus that programs use to talk to
  each other.

### service_helper

`service_helper` is the file a service script loads with `. /etc/init.d/service_helper`. It defines
the functions the script calls: `supervise`, `stop_service`, `check_status` and `wait_bus_name`.
This is the whole file:

<!-- kfs:include fs/etc/init.d/service_helper -->

`supervise` takes an argument vector, not a string. That means you write each word of the command
as its own argument: `supervise mydaemon /usr/sbin/mydaemon --foreground`. The options of
`ksvc supervise`, `--final-exit` among them, are in
[ksvc and service](../../kdos/04-programs/kdos-command.md#ksvc-and-service).

### A script in the base system

`fs/etc/init.d/52_smartd.sh` shows what a finished script looks like. It is the base system's
pattern with one addition, the exit statuses the supervisor is not to restart:

<!-- kfs:include fs/etc/init.d/52_smartd.sh -->

### A script in a port

A port does not carry its service script as a separate file. It writes the script from `build.sh`,
in a quoted heredoc whose delimiter is `KDOS_SH`. A heredoc is a block of text embedded in a shell
script, here the whole service script. Written this way, the script is part of the recipe and
`testing/preflight.sh` can check it.

The [ngircd](#port-ngircd) port shows the pattern. Its script skips until the server has a
configuration file and an account, and runs the daemon as that account:

<!-- kfs:include ports/core/servers/ngircd/build.sh lines=22-51 pin=eba2a08c9c42 -->

The account comes from the port's `postinstall.sh`, which runs on the target at every install and
writes under `PKG_ROOT`:

<!-- kfs:include ports/core/servers/ngircd/postinstall.sh lines=20-23 pin=900e8395b1a6 -->

Why a script lives in the recipe and not beside it, and the rules a `postinstall.sh` keeps, are in
[Shipping a script the port carries](../../kdos/05-developer/writing-ports.md#shipping-a-script-the-port-carries)
and [postinstall.sh](../../kdos/05-developer/writing-ports.md#postinstallsh).

## Usage

### Adding a service to one machine

Follow these steps to run a daemon of your own on a machine that is already installed.

1. Choose the number and the name. List what is there, so you can see the numbers already in use:

   ```bash
   ls /etc/init.d
   ```

2. Write the script as root. This one starts a daemon at `/usr/local/sbin/mydaemon` that stays in
   the foreground when given `--foreground`; replace the three names with yours:

   ```bash
   #!/bin/bash
   . /etc/init.d/service_helper

   NAME="mydaemon"
   DAEMON="/usr/local/sbin/mydaemon"

   case "$1" in
       start)
           if [ ! -x "$DAEMON" ]; then
               echo "[SKIP] $NAME: $DAEMON not found"
               exit 0
           fi
           echo "[KDOS] Starting $NAME..."
           supervise "$NAME" "$DAEMON" --foreground
           ;;
       stop)
           stop_service "$NAME"
           ;;
       status)
           check_status "$NAME"
           ;;
       *)
           echo "Usage: $0 {start|stop|status}"
           exit 1
           ;;
   esac
   ```

   Save it as `/etc/init.d/90_mydaemon.sh`.

3. Make it executable. `rcS` skips a script that is not, without a word:

   ```bash
   sudo chmod 755 /etc/init.d/90_mydaemon.sh
   ```

4. Start it and check it. The first command starts the service, the second reports whether it is
   running, and the third prints the supervisor's log. The log is root's file, so reading it
   needs `sudo`:

   ```bash
   sudo service start mydaemon
   service status mydaemon
   sudo cat /run/kdos-svc.mydaemon.log
   ```

   On the first start the log's first line is the supervisor's
   `[KDOS] (mydaemon) Starting: /usr/local/sbin/mydaemon`.

5. Stop it, and check that the daemon is gone with the supervisor. `pgrep -a` lists the running
   processes whose name matches:

   ```bash
   sudo service stop mydaemon
   pgrep -a mydaemon
   ```

   `pgrep` should print nothing.

6. The service starts at every boot from here on. To keep it installed but off, run
   `sudo service disable mydaemon`.

### Adding a service to the tree

Follow these steps to make a service part of KDOS itself, so that every image built from the tree
carries it. Step 1 or step 2 applies, depending on where the script belongs.

1. **Base system.** Put the script at `fs/etc/init.d/NN_<name>.sh` and make it executable in git
   (mode `100755`, which is how git records an executable file). Copy it into the build root,
   rebuild the package that carries `fs/`, and repack the image, on your machine:

   ```bash
   make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
   ```

   See [The file system](../03-bootstrap/000-file-system.md#running-it-on-its-own).

2. **A port.** Write the script into the port's `build.sh` as above, with
   `install -d "$PKG/etc/init.d"` first and `chmod 755` after. If the service needs an account,
   create it in `postinstall.sh`. Rebuild the port and repack:

   ```bash
   make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
   ```

3. Check the wiring, on your machine:

   ```bash
   testing/preflight.sh
   ```

   Under `fs/etc/init.d`, it refuses:

   - a script that is not executable or not recorded in git as `100755`;
   - a script whose `DAEMON=` line names a `kdos-*` program that no `build.sh` installs.

   In a port, it reads every heredoc opened with `<<'KDOS_SH'`. It refuses one that does not parse
   under `bash -n` (bash's check of a script's syntax, without running it) and, when a build tree
   exists, one whose commands are on no image.

4. A service that listens on the network also needs a firewall rule; see
   [Adding your own rules](../../kdos/02-user-guide/administration.md#adding-your-own-rules).

## Tips

- **Keep the daemon in the foreground.** A daemon that forks into the background looks to the
  supervisor as if it had exited. Every shipped script passes the daemon's own switch for staying
  in the foreground: `-D` for `sshd`, `-F` for [`syslogd`]{.idx}, `-n` for `smartd`, `-d` for
  `chronyd`, `--no-daemon` for `thermald`.

- **The daemon needs no pid file.** A pid file holds a process id, the number the kernel gives
  each running process. The supervisor writes its own process id to `/run/kdos-svc.<name>.pid`,
  where `<name>` is the first argument of `supervise`. `stop` and `status` look for a supervisor
  at the id that file names. No daemon writes a file of that name, so a daemon's own
  `/run/<name>.pid` cannot replace it. Nothing reads the daemon's file either. You have two ways
  to deal with it:

  - Turn it off when the daemon can: `70_sshd.sh` passes `sshd` `-o PidFile=none`.
  - Move it beside the daemon's other run files: `22_syslog.sh` passes `syslogd`
    `-P /run/syslogd/syslogd.pid`.

  A daemon that refuses to start while its pid file exists, as babeld does, must have it turned
  off. Otherwise one killed outright leaves a file that stops every restart.

- **Skip in the script, before supervising.** A daemon that cannot run on this machine and exits
  is restarted every five seconds for as long as the machine is up. Test for what it needs (a
  device, a kernel feature, a configuration file) first, and print `[SKIP]` with the reason.

- **Name a final exit.** Sometimes only the daemon itself can tell that it has nothing to do. In
  that case, find the exit status it uses for that and pass `--final-exit <code>` to `supervise`.
  On that status the supervisor stops instead of restarting the daemon.

- **Name a stop grace when shutting down takes time.** `stop` sends `SIGTERM`, the signal that
  asks a process to exit, and waits for the daemon to exit. If the daemon is still there after
  five seconds, `stop` sends `SIGKILL`, which ends the process at once. Some daemons write data
  out before they exit: a database flushing its buffers, or a file server waiting for its
  children. Such a daemon passes
  `--stop-grace <seconds>` to `supervise`: `76_postgresql.sh` passes 30.

- **Run as an account, not as root.** Put `setpriv --reuid=<user> --regid=<group> --init-groups`
  in front of the daemon, as `79_ngircd.sh` does; the daemon then runs as that user and group.
  Test for the account first, as it does, with `getent passwd <user>` (from
  [musl-utils](#port-musl-utils)).

- **Start every long-running process through `supervise`, never with `&`.** In a shell script,
  `&` after a command runs it in the background. The supervisor points its own output and the
  daemon's at its log forwarder and its input at `/dev/null`, so
  `sudo service start mydaemon | tee out.txt` returns as soon as the script does. A process the
  script backgrounds itself behaves differently in two ways:

  - It keeps the script's output open for as long as it lives, so a pipeline reading that output
    waits as long.
  - Nothing restarts the process when it dies.

  `rcS` writes each script's output to `/run/kdos-init.<name>.log` and prints the file afterwards.

- **A daemon that owns a system-bus name ships no D-Bus activation file.** A bus name is the name
  a daemon claims on the bus so that other programs can call it. An activation file tells the bus
  which program to start when something calls a name that nobody owns. The daemon's build installs
  one in `/usr/share/dbus-1/system-services/`. Delete it from the port's `build.sh`, as the polkit
  and modemmanager ports do, and end `start` with `wait_bus_name <name>` after `supervise`.

  The file causes trouble when a client calls the name before the supervised daemon holds it, or
  while it restarts. The bus then starts a second copy outside the supervisor. The supervised one
  cannot take the name, and is restarted every five seconds for as long as the other copy runs.

- **Name the daemon by its full path**, as every shipped script does. `PATH` is the list of
  directories searched for a command given by name alone. Under `rcS` and `rcK` the `PATH`
  includes `/usr/local`, but a script started by `service` inherits the `PATH` of whatever ran it.

- **Create per-machine state in the init script.** Per-machine state, such as a host key or a
  database created on first start, belongs in the init script, not in the package: whatever a
  package or a `postinstall.sh` writes while the image is built is the same on every machine
  installed from it. `70_sshd.sh` runs `ssh-keygen -A` for this.

## Troubleshooting

**`service` says `service: no service '<name>' — try: service list`.** The file name is wrong: it
must be two digits, `_`, the name and `.sh`.

**`rcS` never runs the script, `service list` does not show it, and `service start` prints
nothing.** The file is not executable. `ls -l /etc/init.d/` must show `-rwxr-xr-x`.

**The boot stops at the script's stage.** `start` did not return. There are two possible causes:

- the daemon was started in the foreground without `supervise`;
- the script waits on a pipe that a process it backgrounded still holds open.

To get the machine back, boot with `emergency` (see
[Init and runlevels](init-and-runlevels.md#single-user-mode)), make the script non-executable with
`chmod -x`, and reboot.

**The supervisor's log shows `Exited with code 127`.** The supervisor could not execute the
command: the path is wrong or the file is not executable. `supervise` runs the command through
`execvp`, the C library call that runs a program, so a bare name is looked up in `PATH`.

**The daemon exits at once and restarts every five seconds.** Most often it forked into the
background and the supervisor saw the parent exit. You can tell from the log, which repeats
`[KDOS] (<name>) Exited with code 0. Restarting in 5s...`, a clean exit, after each `Starting:`
line. Add the daemon's foreground switch. Otherwise read its own complaint in
`/run/kdos-svc.<name>.log` (`sudo less`; the file is root's, mode 0640).

**`service stop` reports `Stopped`, but a process of the daemon keeps running.** A child of the
daemon left the supervisor's process group. A process group is a set of processes that can be
signalled together, and a child that calls `setsid` itself leaves its group. `stop` signals the
group and the daemon's own pid, never such a child. While the service runs, compare the process
groups:

```bash
cat /run/kdos-svc.<name>.pid
ps -eo pid,pgid,args | grep <daemon>
```

The first command prints the supervisor's process id, and the second lists the daemon's processes
with their process groups. The first number is the supervisor's, and every process of the service
should show it in the `PGID` column.

**After the system bus restarts, the daemon runs on but answers nothing on the bus.** It does not
exit when its bus connection closes, so its supervisor never restarts it, and `service status`
still says `[ OK ]`. Supervise it with `supervise --restart-with dbus <name> …`, as
`42_networkmanager.sh` does: the supervisor then restarts it once the new bus is up.

**`testing/preflight.sh` reports `KDOS_SH heredoc:` and a syntax error.** The script inside the
port's heredoc does not parse under `bash -n`. The message after the colon is bash's, and its
line number counts from the first line after `<<'KDOS_SH'`. Keep the delimiter quoted,
`<<'KDOS_SH'`. An unquoted one lets `$1` and `$PATH` expand while the recipe runs, and
`preflight.sh` does not read such a heredoc at all.

**`testing/preflight.sh` reports `KDOS_SH heredoc runs '<command>', which is on no image`.** A
line of the script starts with a program that is in no `bin` or `sbin` directory of the build
tree. Add the port that installs it to the recipe's `depends`, or call a program the image has.

## Known gaps

[Known gaps](../../kdos/06-reference/known-gaps.md) lists nothing for this topic. For a script added
to the tree:
[A clone does not check what it pushes unless you enable the hook](../../kdos/06-reference/known-gaps.md#a-clone-does-not-check-what-it-pushes-unless-you-enable-the-hook).

## See also

- [Adding a root daemon](../../kdos/04-programs/daemons.md#adding-a-root-daemon): the rules KDOS's own daemons keep
- [The shape they share](../../kdos/04-programs/daemons.md#the-shape-they-share): supervision, logging and skipping
- [ksvc and service](../../kdos/04-programs/kdos-command.md#ksvc-and-service): `supervise` and its options
- [Shipping a script the port carries](../../kdos/05-developer/writing-ports.md#shipping-a-script-the-port-carries): the `KDOS_SH` heredoc
- [Services](services.md), [Init and runlevels](init-and-runlevels.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 390.* Previous: [389. Services](services.md) · [Contents](../README.md) · Next: [391. Timers](timers.md)
