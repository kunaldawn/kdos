# Time and NTP

This page is for when the clock shows the wrong time, or when you want to change the time zone or
the servers the time comes from.

KDOS keeps its clock right with [chrony]{.idx}. chrony speaks NTP, the Network Time Protocol, which
lets a computer set its clock from time servers on the network. It starts at boot and needs no
setting. The [time zone]{.idx} is kept in two files that always name the same zone.

The page shows how to:

- check that the clock is synchronised, which means it agrees with a time server;
- set the time zone;
- use other time servers;
- find the cause when the clock is wrong.

Why the zone is written twice, and what else the zone sets, is in the KDOS book's
[kdos-settingsd](../../kdos/04-programs/daemons.md#kdos-settingsd) section.

## Installation

Everything on this page is part of the system already, so there is nothing to install. The table
lists each piece, the port (the KDOS package recipe) it comes from, and what starts it. `chronyd`
is the daemon, a program that runs in the background, and `chronyc` is the command you use to
talk to it.

| What | Port | Started by |
|---|---|---|
| [`chronyd`]{.idx} and [`chronyc`]{.idx} | [chrony](#port-chrony) | [`/etc/init.d/35_chrony.sh`]{.idx}, at every boot |
| The zone database, [`/usr/share/zoneinfo`]{.idx} | [tzdata](#port-tzdata) | read by the C library, nothing to start |
| `org.freedesktop.timedate1`, which sets the zone, the clock and network time | [kdos-settingsd](#port-kdos-settingsd) | [`/etc/init.d/43_settingsd.sh`]{.idx} |
| The **Date & Time** page of System Settings, and the clock in the panel | [plasma-workspace](#port-plasma-workspace) | System Settings |

`org.freedesktop.timedate1` is a D-Bus name. D-Bus is the message bus programs use to call one
another, and the Date & Time page reaches kdos-settingsd through that name.

The two service scripts come from the tree's `fs/` overlay, not from the ports. A file in
`/etc/service.disabled/` named after a service is a marker that keeps it from starting at boot.
The image ships no marker for either, so both start on the live medium, which is KDOS booted from
the image without being installed, and on an installed system. `35_chrony.sh` runs after
`30_network`.

The installer asks for the zone on its Time page and writes it; see
[3. Time](../../kdos/02-user-guide/installation.md#3-time).

## Configuration

Five files are involved in keeping the time and the zone. You only need to edit the first, and
only when you want other time servers. The rest are described here so you know what each one does
when you meet it.

**[`/etc/chrony/chrony.conf`]{.idx}** tells chronyd where to get the time and how to apply it. The
chrony port writes it, in `ports/core/network/chrony/build.sh`:

<!-- kfs:include ports/core/network/chrony/build.sh lines=29-34 pin=76d243384eea -->

Each line is one directive:

- `pool` names the servers. `iburst` sends a quick burst of requests at the start, so the first
  measurement arrives within seconds.
- `driftfile` is where chronyd keeps the rate error of this machine's clock between boots.
- `makestep 1.0 3` lets chronyd step the clock when it is more than one second out, during its
  first three updates only. To step is to jump straight to the right time. The alternative is
  slewing, which runs the clock slightly fast or slow until it catches up.
- `rtcsync` leaves the hardware clock to the kernel. The hardware clock is the battery-backed
  clock on the mainboard that keeps the time while the machine is off. The kernel copies the
  system time to it every eleven minutes once the clock is synchronised. That is the kernel's
  `RTC_SYSTOHC` option, which is on by default and not turned off in the kernel port's
  `ports/core/boot/linux/kdos.config`. No init script runs `hwclock`.

No `allow` line is present, so chronyd serves time to no other machine. Every directive is in
`chrony.conf(5)`.

The file belongs to the package. An upgrade of chrony installs it again over an edited copy. kpkg
is the KDOS package manager, and `kpkg check chrony` lists the edit as
`chrony: config ./etc/chrony/chrony.conf` (see
[Checking an installed root](../../kdos/03-architecture/packaging.md#checking-an-installed-root)).

**`/etc/init.d/35_chrony.sh`** is the service script that starts and stops chronyd. It comes from
`fs/etc/init.d/35_chrony.sh`:

<!-- kfs:include fs/etc/init.d/35_chrony.sh -->

**[`/etc/localtime`]{.idx}** names the machine's time zone. It is a symbolic link, a file that
points at another file, into `/usr/share/zoneinfo`. No package owns it. When nothing is there at
boot, as on every boot of the live medium, the boot script `rcS` links UTC, the zone with no
offset. The lines are from `fs/etc/init.d/rcS`:

<!-- kfs:include fs/etc/init.d/rcS lines=168-174 pin=c9969d56d2ea -->

**[`/etc/profile.d/20-timezone.sh`]{.idx}** sets `TZ`, the environment variable programs read for
the zone, for every login shell. It is not in the tree. The installer writes it, and
kdos-settingsd writes it on every zone change, so the live medium has none until the first one.
The text is in `src/daemons/kdos-settingsd/store.c`:

<!-- kfs:include src/daemons/kdos-settingsd/store.c lines=994-1000 pin=1d4f357ad56c -->

**`/etc/modprobe.d/kdos-regdom.conf`** is the wireless regulatory country, which tells the Wi-Fi
radio which country's rules to follow. The same call writes it from the zone; see
[`/etc/modprobe.d/kdos-regdom.conf`](../../kdos/06-reference/configuration.md#etcmodprobedkdos-regdomconf).

## Usage

### Checking that the clock is synchronised

Use these steps when you want to know whether the time on screen can be trusted.

1. Ask chronyd how far off the clock is and from which server it takes the time. Any account can
   run this command:

   ```bash
   chronyc tracking
   ```

   A `Leap status` of `Normal` means the clock is synchronised. `Not synchronised` means chronyd
   has no usable source yet. `System time` is how far the clock is from the time chronyd has
   measured.

2. List the servers chronyd is using and how each is doing:

   ```bash
   chronyc sources -v
   ```

   The source marked `*` is the one the clock follows. `-v` prints a legend for the columns.

3. Or open System Settings → **Date & Time**, which shows the zone, the clock and whether it is
   set automatically.

### Setting the time zone

Set the zone when the clock is synchronised but shows the wrong local hour. polkit, the service
that decides who may make a system-wide change, lets the person at the machine do it. Anyone else
is asked for an administrator's password.

1. Find the zone's name. It has the form `Area/City`. The list of current zones is the third
   column of `zone1970.tab`, and this command prints that column in alphabetical order, one screen
   at a time:

   ```bash
   grep -v '^#' /usr/share/zoneinfo/zone1970.tab | cut -f3 | sort | less
   ```

2. Set it on System Settings → **Date & Time** → **Time Zone**. From a prompt, you can send the
   same request to timedate1 yourself. This example sets `Europe/Berlin`:

   ```bash
   dbus-send --system --print-reply --dest=org.freedesktop.timedate1 \
       /org/freedesktop/timedate1 org.freedesktop.timedate1.SetTimezone \
       string:Europe/Berlin boolean:true
   ```

   `/etc/localtime`, `TZ` and the Wi-Fi country change together.

3. Check with `date`, which prints the current date and time.

Programs that are already running follow the link too. KDOS's C library, musl, re-reads the link
on the next `tzset()`, the C function that loads the zone. Qt calls `tzset()` before every local
time, so the panel clock moves at its next update. Two kinds of program keep the old zone:

- A C program that never calls `tzset()` keeps the zone it started with until it restarts.
- A shell whose `TZ` names a zone, such as `TZ=Asia/Tokyo`, keeps that zone.

On the live medium, the zone lasts until power-off: `/etc` starts again as the image's at every
boot, and `rcS` links UTC. A persistence store keeps it
([kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).

### Correcting a clock that is far off

chronyd corrects a small offset by running the clock slightly fast or slow. For a large offset
that can take a long time. To step the clock to the right time at once:

```bash
sudo chronyc makestep
```

It answers `200 OK`.

`makestep` needs root, which is why the command starts with `sudo`. chronyc sends it over
chronyd's own socket, `/run/chrony/chronyd.sock`, and only root can reach that socket. A socket of
this kind is a file through which two programs on one machine talk. Run by any other account, the
command goes over `127.0.0.1` instead, the address a machine uses to reach itself, and is answered
`501 Not authorised`. The monitoring commands above go over `127.0.0.1` and need no privilege.

chronyd opens the socket only in a run directory no other account can enter, which is why
`35_chrony.sh` sets `/run/chrony` to mode 0750 at every start.

### Using other time servers

Follow these steps when you want the time from servers of your own choosing in place of the
`pool` in the shipped file.

1. Edit the configuration. The file belongs to root, so open it with `sudoedit`, which lets you
   edit a file as root in your own editor:

   ```bash
   sudoedit /etc/chrony/chrony.conf
   ```

   Replace the `pool` line with your own servers, one `server` line each:

   ```text
   server ntp1.example.net iburst
   server ntp2.example.net iburst
   ```

   chronyd is built with NTS, authenticated NTP, through [gnutls](#port-gnutls); `chronyd -v`
   lists `+NTS`. A server that offers it takes the `nts` option: `server <host> iburst nts`.

2. Restart the daemon so that it reads the file again:

   ```bash
   sudo service restart chrony
   ```

3. Check with `chronyc sources -v` that your servers are listed.

Keep a copy of the edited file, because an upgrade of the chrony package puts the shipped one back
([Configuration](#configuration)).

## Tips

- `TZ=Asia/Tokyo date` shows another zone's time for one command without changing anything.
- The kernel reads the [hardware clock]{.idx} as UTC. Some other systems keep the hardware clock in
  local time. A machine that also boots one of those starts with the clock off by the zone's
  offset, and chronyd steps it at the first update.
- A zone with no country, such as `UTC`, removes the Wi-Fi country file, and the radio returns to
  the world domain, the rules it follows when no country is named, at once.
- `chronyc` with no arguments is an interactive prompt. Type `help` there to list every command.

## Troubleshooting

Each entry starts with what you see, then gives the cause and what to do.

**`chronyc tracking` prints `506 Cannot talk to daemon`.** chronyd is not running. These three
commands show the service's state and its two logs:

```bash
service status chrony
cat /run/kdos-init.chrony.log
sudo cat /run/kdos-svc.chronyd.log
```

The first log is the boot script's output. The second holds chronyd's own messages. Only root can
read it, which is why that command uses `sudo`. The same messages also go to `/var/log/messages`,
tagged `chronyd`; see
[Supervision and logging](../../kdos/04-programs/daemons.md#supervision-and-logging). Start it with
`sudo service start chrony`.

**`sudo chronyc makestep` prints `501 Not authorised`.** chronyd disabled its command socket. Its
log says why, and this command searches the log for the two lines that matter:

```bash
sudo grep 'command socket\|Wrong permissions' /run/kdos-svc.chronyd.log
```

`Wrong permissions on /run/chrony` and `Disabled command socket /run/chrony/chronyd.sock` mean the
directory is open to other accounts. Restart the service, which sets it back to 0750:
`sudo service restart chrony`.

**`Leap status` reads `Not synchronised`, and every source in `chronyc sources` shows `?`.** chronyd
reaches no server. Check that the machine is online. Then check that the names in `chrony.conf`
resolve, which means the network can turn each name into an address: `getent hosts pool.ntp.org`.
The firewall lets every outgoing packet through, and the answers back with it.

**`date` shows UTC on an installed machine.** There are two possible causes. `rcS` links UTC at
boot when nothing is at `/etc/localtime`. A link to a zone file that is not there reads as UTC
too. `ls -l /etc/localtime` shows which; set the zone again as in
[Setting the time zone](#setting-the-time-zone).

**The Date & Time page cannot save.** kdos-settingsd is not running. Check with
`service status settingsd`, and read its log with `sudo cat /run/kdos-svc.kdos-settingsd.log`. A
refusal names the zone it could not find under `/usr/share/zoneinfo`.

**`date` and the desktop's clock disagree.** One of them was started before a zone change. Log out
and in again.

## Known gaps

[Known gaps](../../kdos/06-reference/known-gaps.md) lists nothing for this topic.

## See also

- [The root daemons](../../kdos/04-programs/daemons.md): kdos-settingsd, which serves timedate1
- [Media, colour and time](../../kdos/02-user-guide/administration.md#media-colour-and-time): the zone data and how the zone is set
- [3. Time](../../kdos/02-user-guide/installation.md#3-time): the installer's Time page
- [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts): where the UTC link is made
- [Locale and console](locale-and-console.md): the other settings the profile carries into every login
- [Services](services.md): starting, stopping and disabling a service
- [Logs](logs.md): where chronyd's messages go
- [Live persistence](live-persistence.md): keeping the zone on the live medium

<!-- book-nav -->
---

*Part XVI. System administration, chapter 393.* Previous: [392. Out of memory](out-of-memory.md) · [Contents](../README.md) · Next: [394. Locale and console](locale-and-console.md)
