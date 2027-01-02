# Out of memory

If a program vanished while the machine was short of memory, [kdos-oomd]{.idx} probably ended it. This daemon ends the
program that is starving the machine before the desktop freezes, which the kernel's own
[out-of-memory]{.idx term="out of memory"} killer often does minutes too late. This page shows how to see what it did
and how to steer it. How it chooses is in [kdos-oomd](../../kdos/04-programs/daemons.md#kdos-oomd).

## Installation

The daemon is on the image, from the [kdos-oomd](#port-kdos-oomd) port, and
[`/etc/init.d/57_oomd.sh`]{.idx} starts it at every boot.

## Configuration

There is no configuration file. The daemon acts when both of these are true:

- every running task has waited for memory for 150 ms within one second, which the kernel reports as
  [pressure stall]{.idx term="pressure stall information"};
- at most 10% of memory is available, or at most 25% when swap is full.

It never ends the desktop itself, its login or its sound. `kdos-oomd --protected` prints the names.

Two settings change what it chooses:

- **A memory budget for a [box](../../kdos/06-reference/glossary.md#box).** A box over its budget is the first to lose a
  program. Set `memory = 4G` in `~/.config/kdos/boxes/<box>.conf`; it counts from the next time the daemon chooses. See
  [`~/.config/kdos/boxes/<name>.conf`](../../kdos/06-reference/configuration.md#configkdosboxesnameconf).
- **A process's `oom_score_adj`.** The daemon never ends a process at -500 or lower. The programs it starts inherit the
  value.

## Usage

### Checking that it is running

```bash
service status oomd
```

`kdos doctor` checks it too.

### Finding out what it has done

1. Read every kill in the system log:

   ```bash
   sudo grep kdos-oomd /var/log/messages
   ```

   Each line names the program, its box if it had one, its size and how much memory was left:

   ```text
   kdos-oomd: killed python3 (pid 3485, 1122 MB) — memory pressure avg10 full=1.17 some=1.23, 227 of 3892 MB available
   ```

2. Ask the daemon how many it has ended since it started, and which was last:

   ```bash
   echo status | socat - UNIX-CONNECT:/run/kdos-oomd.sock
   ```

3. Check whether the kernel's own killer acted:

   ```bash
   sudo dmesg | grep -i 'out of memory'
   ```

On the live medium the log is in memory. Copy it before you shut down.

### Watching memory pressure

```bash
cat /proc/pressure/memory
grep -E 'MemTotal|MemAvailable|SwapTotal|SwapFree' /proc/meminfo
```

The `full` line is the share of time in which every task waited for memory, over 10, 60 and 300 seconds.

### Watching it act

Save your work first, because the desktop stalls while the memory fills. `tail` never finds the end of a line in
`/dev/zero` and takes all the memory it can get, and `timeout` stops it after three minutes if nothing else has:

```bash
timeout 180 tail /dev/zero
```

The shell reports `Killed`, and the daemon's log has one more line.

### Keeping one process out of its reach

```bash
sudo choom -n -500 -p <pid>               # a program that is running
sudo choom -n -500 -- <command>           # start one, as root
```

`choom -p <pid>` shows the value. For a boxed application, prefer a memory budget for the box that should go first.

### Turning it off

```bash
sudo service stop oomd
sudo service disable oomd
```

Only the kernel's killer is left then. `sudo service enable oomd` and `sudo service start oomd` bring the daemon back.

## Tips

- A box is measured by the memory of all its programs together, so a browser with many processes counts as one.
- After a scan that found memory short, the daemon waits ten seconds before the next.
- More swap in [zram](zram-and-swap.md) gives the machine more room before the daemon acts.

## Troubleshooting

**`kdos doctor` warns `kdos-oomd not running`.** Start it with `sudo service start oomd`. If it does not stay up, read
`/run/kdos-init.oomd.log`:

- `(PSI off)`: remove `psi=0` from the kernel command line; see
  [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md).
- `/usr/sbin/kdos-oomd not found`: the `kdos-oomd` package is not installed.
- No such file: the service is disabled. Run `sudo service enable oomd`.

**`socat` prints `err not permitted`.** Only root, members of `wheel` and the person at the machine may ask. Use `sudo`.

**The desktop froze and nothing was logged.** Memory may not have been short: look at `/proc/pressure/memory` and
`MemAvailable` as above. Or a protected program took the memory. This lists the largest:

```bash
ps -eo rss,comm --sort=-rss | head
```

**The wrong program was ended.** Give the box that should go first a memory budget, or protect the process that should
stay.

**A large copy makes the machine stall.** A copy fills memory with file data, which counts as available, so the daemon
ends nothing for it. The installer and the programs it runs are protected.

## Known gaps

- How well the daemon chooses between several large programs has been tested on recorded machines only. See
  [Status](../../kdos/06-reference/status.md#daemons).

## See also

- [Who may ask for what](../../kdos/04-programs/daemons.md#who-may-ask-for-what)
- [zram and swap](zram-and-swap.md), [Services](services.md) and [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 397.* Previous: [396. zram and swap](zram-and-swap.md) · [Contents](../README.md) · Next: [398. Time and NTP](time-and-ntp.md)
