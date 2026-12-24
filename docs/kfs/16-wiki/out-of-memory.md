# Out of memory

This page is for you if a program was closed without warning, or if your desktop froze while
something was using a lot of memory.

When a KDOS machine runs [out of memory]{.idx}, a background program called
[kdos-oomd]{.idx} steps in. It is KDOS's out-of-memory daemon (a daemon is a program that runs in
the background, with no window). It ends the program that is starving the machine before the
desktop stops responding. The Linux kernel has an out-of-memory killer of its own, and that one
remains behind the daemon for the case the daemon does not catch.

This page shows you how to:

- check that the daemon is running;
- find out what it killed and why;
- steer its choice;
- turn it off.

How the daemon picks a victim is explained in the KDOS book's
[kdos-oomd](../../kdos/04-programs/daemons.md#kdos-oomd) section. This page does not restate it.

## Installation

You do not need to install anything: the daemon is part of the image and starts at every boot.

The daemon is the [kdos-oomd](#port-kdos-oomd) port, a program of KDOS's own. The build phase
`50_desktop` installs it as `/usr/sbin/kdos-oomd`. Its service script, the file that starts and
stops it, is [`/etc/init.d/57_oomd.sh`]{.idx}, and comes from the tree's `fs/` overlay.

A service is switched off by a marker file in `/etc/service.disabled/`. The image ships no `oomd`
marker there, so the daemon starts at every boot, on the live medium and on an installed system
alike. It runs under the supervisor [`ksvc`](../../kdos/06-reference/glossary.md#ksvc), the program
that watches a daemon and starts it again if it stops.

The daemon depends on a kernel feature called
[pressure stall]{.idx term="pressure stall information"} information
([PSI](../../kdos/06-reference/glossary.md#psi)), the kernel's measure of how much time programs
spend stalled waiting for CPU, memory or I/O. The service script skips the daemon, and prints a
`[SKIP]` line, in two cases: when the binary is missing, or when PSI is off. See
[Services that skip themselves](../../kdos/02-user-guide/administration.md#services-that-skip-themselves).
The kernel is built with PSI on, in `ports/core/boot/linux/kdos.config`:

<!-- kfs:include ports/core/boot/linux/kdos.config lines=32-32 pin=c46bc96311a6 -->

The daemon answers questions on a socket, a file that programs use to talk to each other. The
procedures below read its socket with [`socat`]{.idx}, from the [socat](#port-socat) port, which
the image carries.

## Configuration

The daemon has no configuration file. What it watches for and what it never kills are compiled
into `src/daemons/kdos-oomd/main.c`, so changing them means rebuilding the daemon. Two settings
outside the daemon do change its choice, and they are described at the end of this section.

Five constants in that file set when the daemon acts:

- `KO_TRIGGER` is written into `/proc/pressure/memory`. It is a stall amount in microseconds and
  the window it is measured over.
- `KO_COOLDOWN` is the shortest time between two scans.
- `KO_AVAIL_PCT` is a share of `MemTotal`, the machine's total memory. `MemAvailable` in
  `/proc/meminfo`, the kernel's estimate of the memory it can still hand out without swapping, must
  be at or under that share before a stall kills anything.
- `KO_SWAP_PCT` is a share of `SwapTotal`, the total swap space. Swap is where the kernel moves
  memory that is not in use at the moment. When `SwapFree` is at or under this share, swap counts
  as exhausted.
- `KO_SWAP_AVAIL_PCT` is a higher share of `MemTotal`. It applies instead of `KO_AVAIL_PCT` while
  swap is exhausted. A [zram](zram-and-swap.md) swap is a compressed one held in memory. Once it is
  full, the only memory the kernel can free is program files, and it reads those straight back.

Their values:

<!-- kfs:include src/daemons/kdos-oomd/main.c lines=67-76 pin=18a4dba9fdb1 -->

The programs it never chooses, matched by process name; every process whose name starts with
`pipewire` is spared as well:

<!-- kfs:include src/daemons/kdos-oomd/main.c lines=280-296 pin=5aab71029e8c -->

**`/etc/init.d/57_oomd.sh`**, from `fs/etc/init.d/57_oomd.sh`:

<!-- kfs:include fs/etc/init.d/57_oomd.sh -->

Two settings outside the daemon change its choice:

- **A box's memory budget.** A [box](../../kdos/06-reference/glossary.md#box) is the container a
  boxed application runs in, and each box has a profile, `~/.config/kdos/boxes/<box>.conf`. The
  `memory` key of that profile sets a budget, such as `memory = 4G`. A box whose processes together
  hold more than its budget is the first to lose one. The daemon reads the profile each time it
  chooses, from every `/home/<user>/.config/kdos/boxes/`. An edited budget therefore counts from
  the next choice, with nothing restarted. A profile that is a link, sits below a directory that
  is a link, or is not a regular file is not read, and its box has no budget. The key is described in
  [`~/.config/kdos/boxes/<name>.conf`](../../kdos/06-reference/configuration.md#configkdosboxesnameconf).
- **A process's `oom_score_adj`.** Every process has a value in `/proc/<pid>/oom_score_adj` that
  makes the kernel's own killer more or less likely to pick it. The daemon never chooses a
  process whose value is -500 or lower. Lowering the value needs root. A child inherits it, so a
  program that lowers its own value shields everything it starts afterwards.

## Usage

### Checking that it is running

1. Ask the supervisor whether the service is up:

   ```bash
   service status oomd
   ```

2. Or run the KDOS check, which looks for the daemon's socket:

   ```bash
   kdos doctor
   ```

   It prints `[ ok ] kdos-oomd watching /proc/pressure/memory` when the daemon is up, and a
   `[warn]` line when it is not.

### Finding out what it has done

1. Ask the daemon. This command sends the word `status` to its socket and prints the answer:

   ```bash
   echo status | socat - UNIX-CONNECT:/run/kdos-oomd.sock
   ```

   The socket answers three kinds of caller: root, members of `wheel` (the administrators'
   group), and a user with an active elogind session on the seat, which is the machine's own
   screen and keyboard. The person at the desktop has such a session.
   ([elogind](../../kdos/06-reference/glossary.md#elogind) is the program that keeps track of who
   is logged in.)

   The answer is `ok trigger 'full 150000 1000000', kills 0`. After the first kill it ends
   with `last:` and the victim, its box when it has one, its process id and its size, such as
   `kills 1, last: tail (pid 3801, 3344 MB)`. The count starts again at every start of the
   daemon.

2. Read every kill since the system log started, each with the pressure that caused it. This
   command searches the system log for the daemon's lines:

   ```bash
   sudo grep kdos-oomd /var/log/messages
   ```

   A kill is logged as
   `kdos-oomd: killed <name> [(appbox <box>)] (pid <pid>, <size> MB) — memory pressure avg10 full=<f> some=<s>, <avail> of <total> MB available`.
   For example `kdos-oomd: killed python3 (pid 3485, 1122 MB) — memory pressure avg10 full=1.17 some=1.23, 227 of 3892 MB available`.
   The `avg10` figures in a line can be small, because a stall that fills a one-second window can
   be over before the ten-second average moves.

   The same lines are in `/run/kdos-svc.kdos-oomd.log`. That file also holds the lines from before
   `syslogd`, the program that writes the system log, started. See
   [Supervision and logging](../../kdos/04-programs/daemons.md#supervision-and-logging).

3. Check whether the kernel's own killer acted as well. This command searches the kernel's
   messages for its report:

   ```bash
   sudo dmesg | grep -i 'out of memory'
   ```

### Watching memory pressure

To see how hard the machine is being squeezed, print the kernel's memory pressure readings:

```bash
cat /proc/pressure/memory
```

The `full` line is the share of time every runnable task was stalled on memory, averaged over 10,
60 and 300 seconds.

The daemon acts only when two things are true together:

- the `full` stall within one window of `KO_TRIGGER` reaches its amount; and
- `MemAvailable` is at most `KO_AVAIL_PCT` percent of `MemTotal`, or at most
  `KO_SWAP_AVAIL_PCT` percent while `SwapFree` is at most `KO_SWAP_PCT` percent of `SwapTotal`.

This command prints the four memory figures the second condition uses:

```bash
grep -E 'MemTotal|MemAvailable|SwapTotal|SwapFree' /proc/meminfo
```

A single busy program can stall every task that wants to run while most of memory is still
available. A large copy that recycles the page cache, the memory the kernel uses to hold file
data, is one such program. The daemon leaves it alone.

`avg10` is averaged over ten seconds, so a short stall that fires the trigger can read lower there.

### Watching it act

You can watch the daemon work without risking anything else, with a program that does nothing but
take memory. `tail` keeps a whole line in memory, and `/dev/zero` never ends one. The `timeout 180`
in front stops `tail` after three minutes if nothing else has:

```bash
timeout 180 tail /dev/zero
```

Save your work first, because the desktop stalls while the memory fills.

On a 4 GB machine with zram the shell reports `Killed`, exit status 137, long before `timeout`'s
three minutes are up, after `tail` has grown to about 3.3 GB. `dmesg` shows no kill by the kernel,
and the `status` query above then counts the kill.

### Keeping one process out of its reach

If one program must survive, you can lower its `oom_score_adj` so the daemon never chooses it. The
commands need `sudo` because lowering the value needs root.

1. Start the program with a lowered score:

   ```bash
   sudo choom -n -500 -- <command>
   ```

   or lower the score of one already running:

   ```bash
   sudo choom -n -500 -p <pid>
   ```

   `choom` is from [util-linux](#port-util-linux). Run `choom -p <pid>` to read a score back.

2. Prefer a box budget for a boxed application. A budget makes the box the first candidate when it
   is over it, and leaves the rest of the session alone.

### Turning it off

The first command stops the daemon and the second keeps it from starting at the next boot:

```bash
sudo service stop oomd
sudo service disable oomd
```

The machine then has only the kernel's own killer. `sudo service enable oomd` and
`sudo service start oomd` bring it back.

## Tips

- A box's budget is checked against the resident memory of all its processes added up, so a
  browser with many processes is measured as one. Resident memory is the part of a process's memory
  that is in RAM.
- The daemon scans at most once per cool-down (`KO_COOLDOWN` above). The cool-down is counted from
  the moment a firing finds memory short and scans, whether or not that scan killed anything. A
  firing with memory not yet short starts no cool-down. A second program that keeps the machine
  stalled is killed at the next scan, not at once.
- The live medium keeps `/var/log` in RAM, so a kill logged there is gone after power-off. Note it,
  or copy `/var/log/messages`, before shutting down.
- Swap to zram gives the machine more room before the trigger fires; see
  [zram and swap](zram-and-swap.md).

## Troubleshooting

**`kdos doctor` warns `kdos-oomd not running`.** Read why it did not start, in the log of its
service script:

```bash
cat /run/kdos-init.oomd.log
```

- `[SKIP] kdos-oomd: no writable /proc/pressure/memory (PSI off)`: PSI is switched off. Look for
  `psi=0` in `/proc/cmdline`, the options the kernel was started with, and remove it from the boot
  entry.
- `[SKIP] kdos-oomd: /usr/sbin/kdos-oomd not found`: the `kdos-oomd` package is not installed.
- No log: the service is disabled; `ls /etc/service.disabled/` shows an `oomd` marker.

Start it with `sudo service start oomd`, the command the doctor's warning names.

**`socat` prints `err not permitted`.** The account is not in `wheel` and has no active session on
the seat, as happens over SSH. Run the command with `sudo`. `kdos-oomd --explain <user>` says which
of the two applies.

**The desktop froze and no kill was logged.** Work through these in order:

- Check the count with the `status` query above.
- Check the pressure. A machine whose `full` stall stays under `KO_TRIGGER` does not fire the
  trigger. One whose `MemAvailable` stays above `KO_AVAIL_PCT` percent of `MemTotal`
  (`KO_SWAP_AVAIL_PCT` percent with swap exhausted) kills nothing when the trigger does fire.
- Read `dmesg` for a kill by the kernel.
- If a protected program is the one using the memory, the daemon finds nothing to kill.
  `ps -eo rss,comm --sort=-rss | head` shows the largest.

**The wrong program was killed.** The log line names it and its box. Give the box that should go
first a `memory` budget, or lower the score of the process that should stay, as above. Which of
several large processes the daemon picks is tested only against recorded process tables (see
[Known gaps](#known-gaps)).

**A large copy fires the trigger.** The installer's Copy system step, and any copy of many
gigabytes, streams through the page cache and can stall the machine long enough to fire
`KO_TRIGGER`. This happens most of all with little swap: the installer's Prepare step turns off
every swap area on a disk and leaves only [zram](zram-and-swap.md).

The page cache counts as available memory, so `MemAvailable` stays above a quarter of `MemTotal`
and the daemon kills nothing, even with the zram swap full. The `status` query's count stays where
it was.

The installer's copy is out of reach even when memory does run short. `kinstall` sets its own score
to -900 when an install starts, and `rsync` and every other program the install runs inherit it
(`cat /proc/$(pgrep -x rsync | head -1)/oom_score_adj` during the Copy system step prints `-900`).
Any other copy that must not be killed is started with a lowered score, as *Keeping one process
out of its reach* under [Usage](#usage) shows.

## Known gaps

- [Security](../../kdos/06-reference/known-gaps.md#security): the daemon's choice between several
  large processes is tested only against recorded process tables.
- [Status](../../kdos/06-reference/status.md#daemons) rates the daemon Beta and gives the one run in
  which it fired on a live machine.

## See also

- [kdos-oomd](../../kdos/04-programs/daemons.md#kdos-oomd): how it decides, the socket and how it is tested
- [Who may ask for what](../../kdos/04-programs/daemons.md#who-may-ask-for-what): which groups reach each root daemon
- [Root daemons](../../kdos/03-architecture/security-model.md#root-daemons): the daemons that run as root
- [`~/.config/kdos/boxes/<name>.conf`](../../kdos/06-reference/configuration.md#configkdosboxesnameconf): the `memory` key
- [zram and swap](zram-and-swap.md): the compressed swap that comes before it
- [Services](services.md): starting, stopping and disabling a service
- [Logs](logs.md): the system log and the `/run` logs

<!-- book-nav -->
---

*Part XVI. System administration, chapter 393.* Previous: [392. zram and swap](zram-and-swap.md) · [Contents](../README.md) · Next: [394. Time and NTP](time-and-ntp.md)
