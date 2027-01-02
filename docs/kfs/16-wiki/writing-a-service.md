# Writing a service

To run a program of your own from boot, and have it started again when it dies, write a script in
[`/etc/init.d`]{.idx}. `rcS` runs it at boot, `service` manages it, and
[`ksvc`](../../kdos/06-reference/glossary.md#ksvc) keeps its daemon alive. KDOS has no systemd units.

## Installation

Both things a script needs are on every machine: the [supervisor]{.idx term="supervisor (ksvc)"},
from [kdos-tools](#port-kdos-tools), and `/etc/init.d/service_helper`, which holds the functions a
script calls.

A script you add by hand belongs to no package, so no upgrade replaces or removes it. On the live
medium it is lost at power-off without [persistence](live-persistence.md).

## Configuration

### The contract

| Rule | If you break it |
|:--|:--|
| The file is `/etc/init.d/NN_<name>.sh`: two digits, an underscore, the name | It never runs, and `service` does not find it |
| It is executable | It is skipped without a word |
| It takes `start`, `stop` and `status`, and exits 1 with a usage line for anything else | `service` does nothing useful |
| `start` exits 0 when it started or chose to skip, and non-zero only on a failure | The boot screen marks it failed and shows its last six lines |
| To skip, it prints `[SKIP] <name>: <reason>` | Nothing says why the service is down |
| The daemon stays in the foreground, under `supervise` | The supervisor sees it exit, and starts another every five seconds |
| `start` returns | The boot stops there, because `rcS` waits for each script |
| The name given to `supervise` is at most 64 letters, digits, `_`, `-` and `.` | `ksvc` refuses it: `bad service name` |

The number is the place in the boot order. Choose one above every service yours needs: above
`22_syslog` for logging, `40_dbus` for the system bus, and `30_network` and `42_networkmanager` for
the network.

### service_helper

`supervise NAME COMMAND...` starts the daemon. Write each word of the command as its own argument.
Its options come before the name:

| Option | Use it when |
|---|---|
| `--final-exit CODE` | The daemon exits with this status when it has nothing to do here. It is then not restarted |
| `--stop-grace SECS` | It needs more than five seconds to stop cleanly, such as a database. It is killed after that time |
| `--restart-with dbus` | It is on the system bus, and does not exit when the bus restarts |
| `--facility NAME` | Its output belongs to another syslog facility than `daemon` |

`stop_service NAME` and `check_status NAME` are the other two you need. A daemon that owns a name on
the system bus also calls `wait_bus_name BUSNAME` after `supervise`, so the scripts after it find it
there. When only the desktop needs the name, call `wait_bus_name_later` instead: the boot goes on, and
`rcS` waits for the name at the end.

### A script in a port

A port writes its script from `build.sh`, in a quoted heredoc whose delimiter is `KDOS_SH`, so that
`testing/preflight.sh` can check it. [ngircd](#port-ngircd) skips until the server is set up, and uses an
account of its own:

<!-- kfs:include ports/core/servers/ngircd/build.sh lines=23-52 pin=3fd15b4f7bb9 -->

The account comes from the port's
[`postinstall.sh`](../../kdos/05-developer/writing-ports.md#postinstallsh):

<!-- kfs:include ports/core/servers/ngircd/postinstall.sh lines=20-23 pin=900e8395b1a6 -->

## Usage

### Adding a service to one machine

1. Write `/etc/init.d/90_mydaemon.sh` as root. Replace the name, the path and the switch that keeps
   your daemon in the foreground:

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

2. Make it executable, start it, and read its log:

   ```bash
   sudo chmod 755 /etc/init.d/90_mydaemon.sh
   sudo service start mydaemon
   service status mydaemon
   sudo cat /run/kdos-svc.mydaemon.log
   ```

3. Check that stopping it leaves nothing behind. `pgrep` should print nothing:

   ```bash
   sudo service stop mydaemon
   pgrep -a mydaemon
   ```

It starts at every boot from now on. To keep it but leave it off, run
`sudo service disable mydaemon`.

### Adding a service to the tree

**To the base system.** Put the script in `fs/etc/init.d/`, executable in git (mode `100755`), and
rebuild the package and the image:

```bash
make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
```

**To a port.** Write it from `build.sh` as above, with `install -d "$PKG/etc/init.d"` before it and
`chmod 755` after it. Then rebuild the port:

```bash
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

Run `testing/preflight.sh` in both cases. It refuses a base script that is not executable or that
names a `kdos-*` daemon no recipe installs, and a `KDOS_SH` script that does not parse or that calls a
command the image lacks.

A service that listens on the network also needs
[a firewall rule](../../kdos/02-user-guide/administration.md#adding-your-own-rules).

## Tips

- **Find the daemon's foreground switch.** It is `-D` for `sshd`, `-F` for [`syslogd`]{.idx}, `-n` for
  `smartd`, `-d` for `chronyd` and `--no-daemon` for `thermald`.
- **Test for what it needs before `supervise`**, and skip when that is missing. A daemon that cannot
  run is otherwise restarted every five seconds for as long as the machine is up.
- **Turn its pid file off**, as `70_sshd.sh` does with `-o PidFile=none`. Some daemons refuse to start
  while an old one exists.
- **Run it under its own account**, with `setpriv --reuid=<user> --regid=<group> --init-groups` in
  front of the command. Check first that the account exists.
- **Never start a long-running process with `&`.** Nothing restarts it, and it holds the script's
  output open.
- **Delete the daemon's D-Bus activation file**, in `/usr/share/dbus-1/system-services/`. With it, the
  bus can start a second copy, and the supervised one then restarts for ever without getting its name.
- **Give full paths.** The `PATH` is that of whoever ran `service`.
- **Make host keys and databases in the script, at the first start.** Anything a package writes while
  the image is built is the same on every machine.

## Troubleshooting

**`service: no service '<name>' — try: service list`.** The file name breaks
[the contract](#the-contract).

**The script never runs, and `service start` prints nothing.** It is not executable.

**The boot stops at the script.** `start` did not return: the daemon runs in the foreground without
`supervise`, or a process started with `&` still holds the output. Boot with
[`emergency`](init-and-runlevels.md#single-user-mode), which asks for root's password, make the script
non-executable, and reboot.

**The log shows `Exited with code 127`.** The supervisor could not run the command. The path is wrong,
or the file is not executable.

**The log repeats `Exited with code 0. Restarting in 5s...`.** The daemon went into the background.
Add its foreground switch.

**`service stop` says `Stopped`, but a process remains.** A child called `setsid` and left the
supervisor's process group, which is what `stop` signals. While the service runs, compare the `PGID`
column with the first number:

```bash
cat /run/kdos-svc.<name>.pid
ps -eo pid,pgid,args | grep <daemon>
```

**After the system bus restarts, the daemon runs but does not answer.** Supervise it with
`--restart-with dbus`.

**Preflight reports `KDOS_SH heredoc:` and a syntax error.** The line number counts from the line after
`<<'KDOS_SH'`. Keep the quotes: without them `$1` expands while the recipe runs, and preflight does
not read the script at all.

**Preflight reports `KDOS_SH heredoc runs '<command>', which is on no image`.** Add the port that
installs the command to the recipe's `depends`.

## Known gaps

- [A clone does not check what it pushes unless you enable the hook](../../kdos/06-reference/known-gaps.md#a-clone-does-not-check-what-it-pushes-unless-you-enable-the-hook)

## See also

- [ksvc and service](../../kdos/04-programs/kdos-command.md#ksvc-and-service): the options of `supervise` in full
- [Adding a root daemon](../../kdos/04-programs/daemons.md#adding-a-root-daemon): the rules for KDOS's own daemons
- [Shipping a script the port carries](../../kdos/05-developer/writing-ports.md#shipping-a-script-the-port-carries): why the script is in the recipe
- [Services](services.md), [Init and runlevels](init-and-runlevels.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 392.* Previous: [391. Services](services.md) · [Contents](../README.md) · Next: [393. Timers](timers.md)
