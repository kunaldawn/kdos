# Time and NTP

[chrony]{.idx} sets the clock from time servers on the network, from the first boot and with nothing to
configure. This page shows how to check the clock, set the time zone and use other servers.

## Installation

Everything is on every image:

| Part | Port |
|---|---|
| The daemon [`chronyd`]{.idx} and its command [`chronyc`]{.idx}, the service `chrony` | [chrony](#port-chrony) |
| The time zones, in [`/usr/share/zoneinfo`]{.idx} | [tzdata](#port-tzdata) |
| Changing the zone and the clock, the service `settingsd` | [kdos-settingsd](#port-kdos-settingsd) |

The installer asks for the zone on its [Time page](../../kdos/02-user-guide/installation.md#3-time).

## Configuration

### /etc/chrony/chrony.conf

<!-- kfs:include ports/core/network/chrony/build.sh lines=29-34 pin=76d243384eea -->

- `pool` names the servers, and `iburst` makes the first answer arrive within seconds.
- `driftfile` keeps what chrony has learned about this machine's clock.
- `makestep 1.0 3` lets the clock jump when it is more than a second out, in the first three updates only.
  Later, chrony only speeds it up or slows it down.
- `rtcsync` lets the kernel copy the time to the [hardware clock]{.idx}, which KDOS keeps in UTC.

With no `allow` line, the machine gives the time to no other. `chrony.conf(5)` lists every directive. Keep a
copy of an edited file: an upgrade of chrony puts the shipped one back.

### The time zone

Two files name the [time zone]{.idx}, and you edit neither: [`/etc/localtime`]{.idx}, a link into
`/usr/share/zoneinfo`, and [`/etc/profile.d/20-timezone.sh`]{.idx}, which sets `TZ` at login. With no link, the
boot sets UTC. The zone also decides the [Wi-Fi country](wireless-regulatory-domain.md).

## Usage

### Checking that the clock is synchronised

```bash
chronyc tracking
chronyc sources -v
```

`Leap status : Normal` means the clock is right. In the second list, `*` marks the server it follows.

### Setting the time zone

Find the zone's name, set it, and look at the result:

```bash
grep -v '^#' /usr/share/zoneinfo/zone1970.tab | cut -f3 | sort | less
kdos timezone Europe/Berlin
date
```

The person at the screen needs no password. System Settings → **Date & Time** does the same, and asks for an
administrator's.

The panel's clock follows at once. A program that was already running may keep the old zone until it restarts.
On the live medium the zone is lost at power-off, unless there is a [persistence store](live-persistence.md).

### Correcting a clock that is far off

```bash
sudo chronyc makestep
```

The clock jumps to the right time, and the command answers `200 OK`.

### Using other time servers

Open the file with `sudoedit /etc/chrony/chrony.conf`, and replace the `pool` line with your servers. Add `nts`
for a server that offers authenticated time:

```text
server ntp1.example.net iburst
server ntp2.example.net iburst nts
```

Restart chrony and see that it lists them:

```bash
sudo service restart chrony
chronyc sources -v
```

### Setting the clock by hand

Turn off the automatic time on System Settings → **Date & Time**, and set the clock there.

## Tips

- `TZ=Asia/Tokyo date` prints the time in another zone and changes nothing.
- `chronyc` with no arguments opens a prompt; `help` lists its commands.
- Beside Windows, the clock starts off by the zone's difference. Set Windows to
  [keep the hardware clock in UTC](../../kdos/06-reference/known-gaps.md#beside-windows-the-clock-is-off-by-the-time-zone-until-network-time-sets-it).

## Troubleshooting

**`chronyc tracking` prints `506 Cannot talk to daemon`.** chrony is not running. Start it, and read its log if
it stops:

```bash
sudo service start chrony
sudo cat /run/kdos-svc.chronyd.log
```

**`sudo chronyc makestep` prints `501 Not authorised`.** `/run/chrony` is open to other accounts, and chrony has
closed its command socket. `sudo service restart chrony` repairs it. Without `sudo`, this answer is normal.

**`Leap status` is `Not synchronised` and every source shows `?`.** chrony reaches no server. Check that the
machine is online and that names resolve:

```bash
getent hosts pool.ntp.org
```

**`date` shows UTC on an installed machine.** `ls -l /etc/localtime` shows a link to UTC, or to a zone that does
not exist. [Set the zone](#setting-the-time-zone) again.

**The Date & Time page cannot save.** Start its service, and read the log if it stops:

```bash
sudo service start settingsd
sudo cat /run/kdos-svc.kdos-settingsd.log
```

**`date` and the panel's clock disagree.** One was started before the zone changed. Log out and in again.

## Known gaps

- [Beside Windows, the clock is off by the time zone until network time sets it](../../kdos/06-reference/known-gaps.md#beside-windows-the-clock-is-off-by-the-time-zone-until-network-time-sets-it)

## See also

- [Where each setting is kept](../../kdos/04-programs/daemons.md#where-each-setting-is-kept): the files, and who
  may change them
- [Locale and console](locale-and-console.md), [Wireless regulatory domain](wireless-regulatory-domain.md),
  [Services](services.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 398.* Previous: [397. Out of memory](out-of-memory.md) · [Contents](../README.md) · Next: [399. Locale and console](locale-and-console.md)
