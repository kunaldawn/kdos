# Power management

[elogind]{.idx} suspends, powers off and restarts the machine, for the desktop and at a prompt alike.
Inside a Plasma session, PowerDevil decides when. TLP saves power in the background. The lid, the
[battery]{.idx} and brightness are on [Laptops](laptops.md), and the idle timers on
[Screen lock](screen-lock.md).

## Installation

| Port | Provides | Service |
|:--|:--|:--|
| [elogind](#port-elogind) | Suspend, power-off and restart, and `loginctl` | `elogind` |
| [powerdevil](#port-powerdevil) | The **Power Management** page and the session's policy | |
| [tlp](#port-tlp) | `tlp` and `tlp-stat`: power settings for the hardware | `tlp` |
| [tlp-pd](#port-tlp-pd) | The power profiles, and `tlpctl` | `tlppd` |
| [thermald](#port-thermald) | Intel's heat control | `thermald` |
| [kdos-energyd](#port-kdos-energyd) | [`kdos-energy`]{.idx}, which applications use the processor's power | `energyd` |
| [upower](#port-upower) | The battery readings | |
| [powertop](#port-powertop) | A report of what wakes the processor | |

All are on the image except thermald and powertop, which `sudo kdos update install <port>` adds. The
services start at boot, and `thermald` and `energyd` skip a machine that has nothing for them.

## Configuration

### elogind

KDOS's settings are in `/etc/elogind/logind.conf.d/50-kdos.conf`:

<!-- kfs:include fs/etc/elogind/logind.conf.d/50-kdos.conf lines=37-48 pin=1b53338a5c9c -->

The lid and power key lines apply at the login screen and on a console. Do not lower
`InhibitDelayMaxSec`: it is the time the screen has to lock before the machine sleeps.

`/etc/elogind/sleep.conf.d/50-kdos.conf` turns hibernation off until `kdos-bootctl` finds that the
machine can wake from it.

**A virtual machine with a virtio-gpu display is offered no suspend**, because it might not wake, and
then could only be reset. At boot `elogind`'s script writes `AllowSuspend=no` to
`/run/elogind/sleep.conf.d/60-kdos-virtio-gpu.conf`.

### Programs to run around a suspend

elogind runs every program in `/usr/lib/elogind/system-sleep/` with `pre suspend` before the machine
sleeps, and with `post suspend` after it wakes. TLP's hook is there.

### TLP

KDOS changes none of TLP's settings. TLP reads these files, and a later one wins:

| File | What it is |
|:--|:--|
| `/usr/share/tlp/defaults.conf` | TLP's defaults. Do not edit it |
| `/etc/tlp.d/*.conf` | Your files, in name order |
| [`/etc/tlp.conf`]{.idx} | Every setting, commented out |

Battery charge limits are TLP's too; see [Charge thresholds](laptops.md#charge-thresholds).

## Usage

### Suspending, powering off and restarting

Use the Application Launcher's Leave buttons, or `Ctrl+Alt+Del`. The sleep key suspends. From a prompt:

```bash
loginctl suspend
loginctl poweroff
loginctl reboot
```

`kdos-power suspend`, `poweroff` and `reboot` do the same. The person at the machine needs no password.
Over ssh, put `sudo` in front.

`loginctl hibernate` needs a swap area on disk as large as memory. This command says whether the machine
qualifies, and what it lacks (see
[Hibernation](../../kdos/03-architecture/boot-and-init.md#hibernation)):

```bash
sudo kdos-bootctl hibernate
```

### Switching the power profile

Use the slider in the battery applet, or:

```bash
tlpctl list               # power-saver, balanced, performance, and which is in force
tlpctl set power-saver
```

### Reading what TLP has applied

```bash
sudo tlp-stat -s          # the state, the power source and the profile
sudo tlp-stat -c          # every setting, and the file it came from
sudo tlp-stat -b          # the battery and its charge limits
sudo tlp-stat -p          # the processor
```

### Changing a TLP setting

1. Write a file such as [`/etc/tlp.d/50-local.conf`]{.idx}, with one `KEY=value` to a line. The names
   are in `/etc/tlp.conf`. For example:

   ```ini
   CPU_ENERGY_PERF_POLICY_ON_BAT=power
   ```

2. Apply it and check it:

   ```bash
   sudo tlp start
   sudo tlp-stat -c
   ```

On battery TLP uses `balanced`, and on mains `performance`. When you plug in or out, it changes the
profile only if the one in force is the default of the source you left, so a profile you chose stays.
`sudo tlp bat` and `sudo tlp ac` hold one whatever the source, until the next `tlp start` or boot.

### Seeing what uses the power

```bash
kdos-energy               # each application's share; --json for a program
sudo powertop             # what wakes the processor
```

`kdos-energy` counts the processor only, in shares and not in watt-hours. Root and members of `wheel`
may read it. A change on powertop's *Tunables* tab lasts until the next boot.

## Tips

- This lists what is holding off a suspend:

  ```bash
  qdbus6 --system org.freedesktop.login1 /org/freedesktop/login1 org.freedesktop.login1.Manager.ListInhibitors
  ```

- `cat /sys/power/mem_sleep` shows the kind of suspend in brackets. Where `deep` is offered too,
  `mem_sleep_default=deep` on the
  [kernel command line](boot-menu-and-kernel-parameters.md#adding-a-parameter-to-every-boot-of-an-installed-machine)
  chooses it.

## Troubleshooting

**`loginctl suspend` is refused or asks for a password.** You are not in the active session at the
machine. Use `sudo`.

**Suspend does nothing.** A program is holding it off; list them as in [Tips](#tips). Then run
`sudo grep elogind /var/log/messages`.

**The network is gone after waking.** Check `service status networkmanager` and
`service status elogind`. Both must run.

**The session wakes unlocked.** See [Screen lock](screen-lock.md#troubleshooting).

**`thermald` does not run.** It serves Intel processors only, and leaves models it does not know.
`/run/kdos-init.thermald.log` and `sudo grep thermald /var/log/messages` say which.

**`kdos-energy` says that the daemon is not running.** Run `sudo service start energyd`. A processor
with no energy counter, as in most virtual machines, cannot run it, and the message says so.

**The fan runs hard on an Intel laptop.** Check `service status thermald` and `sudo tlp-stat -p`.

## Known gaps

- [A virtio-gpu machine is offered no suspend](../../kdos/06-reference/known-gaps.md#a-virtio-gpu-machine-is-offered-no-suspend)
- [Hibernation needs a disk swap as large as memory](../../kdos/06-reference/known-gaps.md#hibernation-needs-a-disk-swap-as-large-as-memory)

## See also

- [kdos-energyd](../../kdos/04-programs/daemons.md#kdos-energyd)
- [Locking, idle and power](../../kdos/02-user-guide/desktop.md#locking-idle-and-power)
- [sudo, PAM and polkit](sudo-pam-polkit.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 433.* Previous: [432. Graphics drivers](graphics-drivers.md) · [Contents](../README.md) · Next: [434. Laptops](laptops.md)
