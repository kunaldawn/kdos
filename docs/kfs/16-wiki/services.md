# Services

A [service]{.idx} is something the system sets up or starts for you at boot. Many services are
daemons, which are programs that keep running in the background. You would come to this page to
see what is running, to start or stop one of these programs, or to choose whether it starts at
boot.

On KDOS a service is a script in `/etc/init.d` named `NN_name.sh`. At boot,
[`rcS`](../../kdos/06-reference/glossary.md#rcs), the script that brings the system up, runs every
enabled one in numeric order. The long-running daemons among them are kept alive by
[`ksvc`](../../kdos/06-reference/glossary.md#ksvc), the
[supervisor]{.idx term="supervisor (ksvc)"}: a program that watches a daemon and starts it again
when it exits.

This page covers managing services by hand:

- listing them and their state;
- starting, stopping and restarting one;
- choosing which start at boot;
- finding out why one did not start.

Adding a service of your own is on [Writing a service](writing-a-service.md). Scheduled jobs are on
[Timers](timers.md). Every command on this page runs on a running KDOS machine.

Any account can run `service list`, `service status` and `ksvc check`. Starting, stopping, enabling
and disabling a system service needs `sudo`, the command that runs another command as root, the
administrator account.

## Installation

You do not install anything to get services: they are part of every image. Three things provide
them.

- [kdos-tools](#port-kdos-tools) installs the supervisor, `/usr/sbin/ksvc`. It also installs
  `/usr/sbin/service`, the command that manages services, which is a link to the supervisor:

<!-- kfs:include src/system/kdos-tools/build.sh lines=25-35 pin=aac91cf4ed51 -->

- The base filesystem, `fs/etc/init.d/` in the tree, supplies the scripts every image has. It also
  supplies `/etc/init.d/service_helper`, the shell functions those scripts call.
- Ports add scripts of their own from their `build.sh`, so a script exists only while its package is
  installed. [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts)
  in the KDOS book lists both sets, and [Services](../../kdos/02-user-guide/administration.md#services) says what
  each one starts. On a running machine, this command shows the complete list:

  ```bash
  ls /etc/init.d
  ```

Which services start at boot differs between the live
[medium](../../kdos/06-reference/glossary.md#medium), the USB stick or disc image KDOS boots from,
and an installed system. A service is switched off by a marker, an empty file in
`/etc/service.disabled`. The Configuration section below describes it.

| | Live medium | Installed system |
|:--|:--|:--|
| Markers in `/etc/service.disabled` | `sshd`, from the image | The [live session]{.idx term="live system"}'s markers, copied with the rest of the root. The installer then writes or removes one for each of its five service choices. The SSH server is off unless chosen; CUPS is on unless unticked |
| Where a change is kept | In memory, gone at power-off, unless a persistence store exists; see [Live persistence](live-persistence.md) | On the root filesystem |

The installer's five choices, and the `services` key of an answer file, are in
[Answer files](../../kdos/04-programs/kinstall.md#answer-files).

## Configuration

Three things decide how a service behaves: a marker that says whether it starts at boot, a shared
file of helper functions, and the service's own script.

### /etc/service.disabled/

This directory decides which services start at boot. To disable a service, put an empty file here
named after the service. To enable it, remove that file. Nothing else records whether a service
starts at boot. This page calls such a file a marker.

The image ships one marker, `fs/etc/service.disabled/sshd`. The rules are in the configuration
reference's [entry for the marker](../../kdos/06-reference/configuration.md#etcservicedisabledname).

The installer writes or removes the markers for the services in its table:

<!-- kfs:include src/system/kinstall-core/conf.c lines=29-35 pin=09936ab49b18 -->

The last field is whether the service is on by default.

### /etc/init.d/service_helper

This file holds the shell functions that service scripts share. Every supervised script sources
it, which means the script reads the file in and can then call its functions. Three of the
functions are thin wrappers over `ksvc`:

<!-- kfs:include fs/etc/init.d/service_helper lines=48-58 pin=e25ef977dc8e -->

The fourth function is `wait_bus_name NAME`. It concerns D-Bus, the message bus that programs use
to call one another. The system bus is the one shared by the whole machine, and a daemon takes a
name on it so that others can find it. `wait_bus_name NAME` returns once `NAME` has an owner on
the system bus. If that has not happened after ten seconds, it prints
`[WARN] NAME is not on the system bus after 10 seconds` and returns status 1. A status is the
number a command hands back when it ends: 0 means success and any other number means failure.

These scripts call it after `supervise`:

- `40_dbus.sh` waits for `org.freedesktop.DBus`;
- `40_elogind.sh` waits for `org.freedesktop.login1`;
- `41_polkitd.sh` waits for `org.freedesktop.PolicyKit1`;
- `42_modemmanager.sh` waits for `org.freedesktop.ModemManager1`;
- `43_settingsd.sh`, `44_accounts.sh`, `46_sysupdated.sh`, `55_powerd.sh` and `56_tlppd.sh` wait
  for the names their own daemons take.

So each of those daemons answers on the bus before the scripts after it start.

`42_networkmanager.sh`, `45_avahi.sh`, `48_iio-sensor-proxy.sh` and `60_bluetooth.sh` do not
wait. A script after them can therefore start before NetworkManager, avahi, iio-sensor-proxy or
bluetoothd has its name on the bus.

A D-Bus activation file tells the bus which program to start when something calls a name that
nobody owns. A daemon `ksvc` supervises has no D-Bus activation file, so the bus never starts a
second copy of it. A call to its name while it is stopped is refused with `ServiceUnknown`; see
[How polkit and ModemManager are started](../../kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started).

### A service script

Here is a typical script, `70_sshd.sh`, which runs the SSH server. Its `start` checks that the
daemon exists and starts it under the supervisor in the foreground, which means the daemon stays
attached to the supervisor instead of detaching itself. Its `stop` and `status` ask the supervisor:

<!-- kfs:include fs/etc/init.d/70_sshd.sh -->

A service has two names, and they can differ:

- The service's name is the one every `service` command takes. It comes from the file name: `sshd`
  for `70_sshd.sh`.
- The supervisor's name is the one the script passes to `supervise` (its `NAME`). The supervisor's
  files under `/run` carry this name.

For example, `35_chrony.sh` is the service [`chrony`]{.idx} and supervises `chronyd`,
`22_syslog.sh` is `syslog` and supervises `syslogd`, and `30_network.sh` is `network` and
supervises `dhcpcd`.

## Usage

### Listing services

1. List every service, whether it starts at boot, and its current state:

   ```bash
   service list
   ```

   Each service gets one line with three parts:

   - the service name;
   - `[ENABLED]` or `[DISABLED]`, which says whether it starts at boot;
   - the first line the script's own `status` printed, cut to the terminal's width.

   Some scripts print more than one line. `utmps` prints a line for each of `utmpd` and `wtmpd`,
   `timers` prints one per job, and `tlp` prints its whole status report. Such a script gets
   ` (+N more)` after its first line, and `service status <name>` shows the rest.

   A script whose `status` prints nothing shows `—`: `modules` and `userdirs` always, and `lvm`
   on a machine with no logical volumes.

2. Ask about one service:

   ```bash
   service status sshd
   ```

   A supervised service gives one of three answers:

   - `[ OK ] sshd  (pid N)` when its daemon is running. `N` is the pid, the number the system
     gives each running process.
   - `[DOWN] sshd` when it is not.
   - `[FAIL] sshd  (exited with code N; restarting)` while its daemon keeps exiting and the
     supervisor keeps starting it again (see Troubleshooting).

   A service with no daemon reports what it applied instead. The meaning of each report is in
   [Services with no daemon](../../kdos/02-user-guide/administration.md#services-with-no-daemon).

### Starting, stopping and restarting

These commands act on the running system. They do not change what starts at the next boot.

1. Start, stop or restart a service for this boot only:

   ```bash
   sudo service start cups
   sudo service stop cups
   sudo service restart cups
   ```

   What each one does:

   - `start` on a service that is already running starts nothing: it prints
     `[SKIP] <name>: already supervised (pid N)`.
   - `stop` sends a supervised daemon `SIGTERM`, the signal that asks a process to exit. The
     daemon is stopped as soon as it exits after `SIGTERM`, and killed if it is still running when
     its stop grace runs out (five seconds unless the script named another).
   - `restart` runs the script's `stop`, waits a second and runs its `start`.

   `cups`, the printing service, takes its two companions with it. `80_cups.sh` starts
   `cups-browsed` and `ipp-usb` after `cupsd` and stops them before it. Either one started while
   `cupsd` is not running prints `[SKIP] <name>: CUPS is off`.

2. You can shorten a name. A name that matches no script exactly is matched as part of one, so
   `service status ssh` reaches `70_sshd.sh`. Rely on this only for `status`, `start`, `stop` and
   `restart`; see the warning under
   [Choosing what starts at boot](#choosing-what-starts-at-boot).

3. The script can also be run directly, which is what `service` does:

   ```bash
   sudo /etc/init.d/80_cups.sh start
   ```

### Choosing what starts at boot

Enabling or disabling a service changes what happens at the next boot. It does not touch the
service that is running at the moment.

1. Find the exact service name in the first column of `service list`.
2. Disable or enable it:

   ```bash
   sudo service disable bluetooth
   sudo service enable bluetooth
   ```

   `disable` creates [`/etc/service.disabled/bluetooth`]{.idx} and `enable` removes it. Neither
   starts or stops the service now; do that with `start` or `stop`.

3. Check the marker. This command lists the markers:

   ```bash
   ls /etc/service.disabled
   ```

Always give the full name to `enable` and `disable`. They accept part of a name too, but they write
the marker under the name exactly as typed, and the boot looks for the script's own name. A
shortened name therefore succeeds and changes nothing.

### Turning the SSH server on and off

The SSH server lets you log in to this machine from another one over the network. It is tied to its
firewall rule. An administrator (a member of the `wheel` group) opens both at once:

```bash
kdos-power firewall ssh on
```

This command does four things:

- it removes `/etc/service.disabled/sshd`;
- it starts `70_sshd.sh`, and the first start also generates the host keys, the keys that
  identify this machine to anyone who connects;
- it opens the SSH port in the firewall, which shows as a `tcp dport 22 accept` rule in the
  output of `nft list ruleset`;
- it prints `ok ssh on`.

`off` puts the marker back, stops the server, closes the port and prints `ok ssh off`. See
[Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service).

### Turning NetworkManager off

NetworkManager is the daemon that manages the machine's network connections. The fallback for a
machine without it is a DHCP client, a program that asks the network for an address.

1. Disable and stop it:

   ```bash
   sudo service disable networkmanager
   sudo service stop networkmanager
   ```

2. Start the fallback DHCP client for this boot. From the next boot on, `30_network` starts it by
   itself:

   ```bash
   sudo service start network
   ```

Nothing else starts NetworkManager again. It has no D-Bus activation file, the file that would let
the bus start it on request. So a call to its name while it is stopped, such as the ones the
network applet makes in every desktop session, fails with
`org.freedesktop.DBus.Error.ServiceUnknown` and starts nothing. The marker is the only switch. The
same holds for every daemon a service script supervises; see the configuration reference's
[entry for the marker](../../kdos/06-reference/configuration.md#etcservicedisabledname).

## Tips

- `ksvc check <name>` asks the supervisor directly. It takes the name a script passed to
  `supervise`, so the command is `ksvc check chronyd`, not `chrony`. Given the service's name
  instead, it finds no pid file (the file where the supervisor records its process number) and
  answers `[DOWN] chrony` while the daemon runs. It is also how one periodic job is checked, under
  the name `kdos-timer-<job>`.
- A service has two logs. A supervised daemon's output is in `/run/kdos-svc.<name>.log`, under the
  supervisor's name, and in the system log tagged with that name. What its script printed at boot
  is in `/run/kdos-init.<service>.log`, under the service name. See [Logs](logs.md).
- A service that is enabled can still skip itself at boot. It then prints a `[SKIP]` line with the
  reason, for example
  `[SKIP] ngircd: no /etc/ngircd.conf (/usr/share/doc/ngircd/sample-ngircd.conf is the template)`.
  A script written this way changes nothing at install time: the service starts once its
  configuration exists.
- A skipped service's stage on the boot splash, the screen shown while the system starts, reads
  `SKIP` rather than `OK`. `rcS` closes a stage with `kdos-splash skip` when its script exits 0
  after a line starting `[SKIP]`, and the script's log has no `Supervisor started` or
  `already supervised` line from `ksvc`. A stage that skipped one part and started another reads
  `OK`.
- `kdos doctor` checks that `kdos-powerd`, `kdos-energyd` and `kdos-oomd` are running, by their
  sockets, the files through which other programs reach them. It warns about each one that is
  not, and gives the `service start` command that starts it. On a machine with no
  [RAPL](../../kdos/06-reference/glossary.md#rapl) energy counters, most virtual machines among
  them, it reports
  `[skip] no RAPL energy domain on this machine — per-app energy cannot be measured here at all`
  instead of a stopped `kdos-energyd`, whose script skips it there.
- `kdos restarts` lists the processes still running files that an upgrade replaced. Restart a
  daemon among them with `sudo service restart <service>`, using the service's name, not the
  process's.

## Troubleshooting

Each entry below starts with the message or symptom you see, then says what it means and what to
do.

**`service: no service 'x' — try: service list`.** No `/etc/init.d/NN_x.sh` exists, and no service
name contains `x`. Check `ls -l /etc/init.d`, which lists the files there. A name that is not two
digits, an underscore, a name and `.sh` is not a service. A port's script is missing when the port
is not installed.

**`service start x` prints nothing and the service is not in `service list`.** The script is not
executable, which means the file lacks the permission that lets the system run it. `service list`,
`rcS` and [`rcK`](../../kdos/06-reference/glossary.md#rck), the script that stops the services at
shutdown, skip it, and `service` fails to run it without a message. Run
`sudo chmod 755 /etc/init.d/NN_x.sh` to make it executable.

**A disabled service still starts at boot.** The marker has the wrong name. Compare
`ls /etc/service.disabled` with the first column of `service list`, remove the wrong marker, and
run `sudo service disable <full name>`.

**A service is `[DOWN]` after boot.** Read what its script printed:

```bash
cat /run/kdos-init.<service>.log
```

A `[SKIP]` line gives the reason the script did not start the daemon. The scripts that skip
themselves on unsuitable hardware are listed in
[Services that skip themselves](../../kdos/02-user-guide/administration.md#services-that-skip-themselves).

**The daemon keeps restarting.** The supervisor restarts it five seconds after every exit.
`service status` then gives one of these answers:

- `[FAIL] <name>  (exited with code N; restarting)` between the starts;
- `[FAIL] <name>  (exited with code N, M failed starts in a row; restarting)` once it has failed
  more than once in a row;
- `[FAIL] <name>  (crash loop: M failed starts in a row, …)` while a daemon that failed twice in
  a row is running again and has not yet lasted a minute.

The supervisor counts failed starts by these rules:

- An exit with a non-zero status counts as a failed start.
- So does an exit with status 0 within five seconds of the start.
- A failure after a minute or more of running starts the count again at one.
- An exit with status 0 after five seconds clears it.

The supervisor keeps that state in `/run/kdos-svc.<name>.state`. Its log shows each exit and the
daemon's own last words. This command prints the last 40 lines of it:

```bash
sudo tail -n 40 /run/kdos-svc.<name>.log
```

Lines of the form `[KDOS] (<name>) Exited with code <N>. Restarting in 5s...` repeat. Correct what
the daemon complains about, then run `sudo service restart <service>`.

**`[KDOS] (smartd) Exited with code 17, a final status: not restarting`.** The daemon decided it has
nothing to do on this machine, and its script told the supervisor that this exit is final. On a
virtual machine `smartd` ends this way, finding no disk that reports SMART data (the health
figures a disk keeps about itself), and `service status smartd` then answers `[DOWN] smartd`.
`thermald` ends the same way on an Intel machine with nothing for it to drive. On any other
processor its script skips it with
`[SKIP] thermald: not an Intel processor`. Nothing needs fixing; disable the service to skip it at
boot.

**`[FAIL] <name>  (supervisor gone; daemon pid N still running)`.** The supervisor was killed and
its daemon was left running. `service start` will not start a second copy beside it: it waits
for that daemon for the stop grace and then refuses with `[FAIL]`. Stop it, then start the
service again:

```bash
sudo service stop <service>
sudo service start <service>
```

**`service: unknown command '<word>' — try: service help`.** The words are in the wrong order.
`service` takes the verb first and the service name second. The name is the one from the script's
file name, not the daemon's:

```bash
sudo service start powerd
```

## Known gaps

- [LVM volume groups are activated only at boot](../../kdos/06-reference/known-gaps.md#lvm-volume-groups-are-activated-only-at-boot):
  `03_lvm` runs once
- The live image's accounts have known passwords; see
  [Security](../../kdos/06-reference/known-gaps.md#security)

## See also

- [Services](../../kdos/02-user-guide/administration.md#services): every shipped script and what it starts
- [ksvc and service](../../kdos/04-programs/kdos-command.md#ksvc-and-service): the reference for both commands
- [Supervision and logging](../../kdos/04-programs/daemons.md#supervision-and-logging): how the supervisor runs a daemon
- [The daemons](../../kdos/04-programs/daemons.md): KDOS's own root daemons and their scripts
- [Init and runlevels](init-and-runlevels.md), [Writing a service](writing-a-service.md),
  [Timers](timers.md), [Logs](logs.md), [Time and NTP](time-and-ntp.md),
  [Out of memory](out-of-memory.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 385.* Previous: [384. Init and runlevels](init-and-runlevels.md) · [Contents](../README.md) · Next: [386. Writing a service](writing-a-service.md)
