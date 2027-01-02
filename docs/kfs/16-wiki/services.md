# Services

A [service]{.idx} is a script in `/etc/init.d` named `NN_name.sh`.
[`rcS`](../../kdos/06-reference/glossary.md#rcs) runs every enabled one at boot, in the order of
the numbers. The daemons they start are watched by
[`ksvc`](../../kdos/06-reference/glossary.md#ksvc), the
[supervisor]{.idx term="supervisor (ksvc)"}, which starts a daemon again when it exits.

Anyone can list services and read their status. Starting, stopping, enabling and disabling need
`sudo`. To add a service, see [Writing a service](writing-a-service.md).

## Installation

Services are part of every image. `service` and `ksvc` are one program, from
[kdos-tools](#port-kdos-tools). The base filesystem brings most of the scripts, and a port brings
its own when you install it.

[What starts at boot](../../kdos/02-user-guide/administration.md#what-starts-at-boot) says what each
service does, and
[Servers you set up](../../kdos/02-user-guide/administration.md#servers-you-set-up) what each server
waits for.

The installer asks about five services: NetworkManager, Bluetooth, the sound levels and printing,
which are on unless you turn them off, and the SSH server, which is off. On the live medium a change
is lost at power-off, unless you have set up [persistence](live-persistence.md).

## Configuration

### /etc/service.disabled/

An empty file here, named after a service, keeps that service from starting at boot. We call it a
marker. Nothing else records the choice. The image ships one marker, `sshd`.

### /etc/init.d/service_helper

Every supervised script loads this file and calls its functions:

| Function | Does |
|---|---|
| `supervise NAME COMMAND...` | Starts the daemon under `ksvc` |
| `stop_service NAME` | Stops it |
| `check_status NAME` | Prints its state |
| `wait_bus_name NAME` | Waits until the daemon has its name on the system bus, ten seconds at most, then warns and returns 1 |
| `wait_bus_name_later NAME` | Lets the boot go on, and has `rcS` wait for the name after the last script |

D-Bus itself, elogind, polkitd, ModemManager, AccountsService, `kdos-settingsd`, `kdos-sysupdated`
and `kdos-powerd` are waited for, so the scripts after them find them answering. TLP's `tlppd` is
waited for at the end of the boot. NetworkManager, Avahi, `iio-sensor-proxy` and Bluetooth are not
waited for.

The bus never starts a supervised daemon by itself. While one is stopped, a call to it fails with
`ServiceUnknown`.

### A service script

`70_sshd.sh` is a typical one:

<!-- kfs:include fs/etc/init.d/70_sshd.sh -->

A service has two names, and they can differ. `service` takes the one from the file name. `ksvc` and
the log files under `/run/kdos-svc.*` use the one the script passes to `supervise`:

| `service` | `ksvc` |
|---|---|
| [`chrony`]{.idx} | `chronyd` |
| `syslog` | `syslogd` |
| `network` | `dhcpcd` |

## Usage

### Listing services

```bash
service list
service status sshd
```

`service list` prints each service's name, `[ENABLED]` or `[DISABLED]` for the next boot, and the
first line of its status. ` (+N more)` means that the status has more lines, and `—` that the script
reports none.

A supervised daemon is `[ OK ]` with its process id, `[DOWN]`, or `[FAIL]` when it keeps exiting.
[Some services have no daemon](../../kdos/02-user-guide/administration.md#services-with-no-daemon)
and report what they applied.

### Starting, stopping and restarting

These act now, and change nothing for the next boot:

```bash
sudo service start cups
sudo service stop cups
sudo service restart cups
```

`start` leaves a running service alone. `stop` sends `SIGTERM`, and kills the daemon if it is still
there after five seconds, or after the longer time its script names. `cups` starts and stops
`cups-browsed` and `ipp-usb` with it.

Here, and for `status`, part of a name is enough: `ssh` finds `sshd`.

### Choosing what starts at boot

```bash
sudo service disable bluetooth
sudo service enable bluetooth
```

`disable` writes the marker and `enable` removes it. Neither touches the running service, so use
`stop` or `start` as well.

**Give the full name that `service list` prints.** The marker gets exactly the name you type, so a
shortened one succeeds and changes nothing.

### Turning the SSH server on and off

An administrator turns the server and its firewall rule on together:

```bash
kdos-power firewall ssh on
```

This removes the marker, starts `sshd`, which makes the host keys the first time, and opens port 22.
`off` stops the server, closes the port and puts the marker back. See [SSH server](ssh-server.md).

### Turning NetworkManager off

```bash
sudo service disable networkmanager
sudo service stop networkmanager
sudo service start network
```

`network` is a plain DHCP client. From the next boot it starts by itself, because NetworkManager is
disabled.

## Tips

- `ksvc check chronyd` asks the supervisor directly. It needs the supervisor's name, and answers
  `[DOWN]` for `chrony` even while the daemon runs.
- `kdos restarts` lists the daemons still running files that an update replaced. Restart each with
  `sudo service restart <service>`.
- `kdos doctor` warns when `kdos-powerd`, `kdos-energyd` or `kdos-oomd` is down, and names the
  command that starts it.

## Troubleshooting

**`service: no service 'x' — try: service list`.** No script has that name. A port's script is there
only while the port is installed.

**`service: unknown command '<word>' — try: service help`.** The verb comes first:
`sudo service start powerd`.

**`service start x` prints nothing, and `service list` does not show it.** The script is not
executable. Run `sudo chmod 755 /etc/init.d/NN_x.sh`.

**A disabled service still starts at boot.** The marker has the wrong name. Compare
`ls /etc/service.disabled` with `service list`, remove the wrong file, and disable the service by its
full name.

**A service is `[DOWN]` after boot.** Read what its script said:

```bash
cat /run/kdos-init.<service>.log
```

A `[SKIP]` line gives the reason, such as hardware this machine lacks. A server waits for its
configuration. `ngircd` names its template, `/etc/ngircd.conf.example`.

**The daemon keeps restarting.** `service status` says `exited with code N; restarting`, or
`crash loop` when it has failed twice or more in a row and has not yet run for a minute. An exit with
status 0 within five seconds counts as a failure too. Read its last words, correct the cause and restart it:

```bash
sudo tail -n 40 /run/kdos-svc.<name>.log
```

**The log says `a final status: not restarting`.** The daemon found nothing to do here, and that is
normal. `smartd` does this in a virtual machine with no disk to watch. Disable the service to skip it
at boot.

**`[FAIL] <name>  (supervisor gone; daemon pid N still running)`.** The supervisor was killed.
`start` refuses while the old daemon runs, so stop the service first, then start it.

## Known gaps

- [LVM volume groups are activated only at boot](../../kdos/06-reference/known-gaps.md#lvm-volume-groups-are-activated-only-at-boot):
  the `lvm` service runs once.
- [The live medium's accounts have known passwords](../../kdos/06-reference/known-gaps.md#security),
  which matters before you turn `sshd` on.

## See also

- [Services](../../kdos/02-user-guide/administration.md#services): the short guide, and your own user services
- [ksvc and service](../../kdos/04-programs/kdos-command.md#ksvc-and-service): every command and option
- [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts): the boot order
- [Supervision and logging](../../kdos/04-programs/daemons.md#supervision-and-logging): how a daemon is run
- [Init and runlevels](init-and-runlevels.md), [Timers](timers.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 391.* Previous: [390. Init and runlevels](init-and-runlevels.md) · [Contents](../README.md) · Next: [392. Writing a service](writing-a-service.md)
