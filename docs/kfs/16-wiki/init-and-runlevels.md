# Init and runlevels

[init]{.idx} is process 1 and starts everything else on a KDOS machine. This page shows how to read its state, change its
table, get a root shell for a repair, and shut down. Starting and stopping services is on [Services](services.md).

## Installation

KDOS uses System V init, from [sysvinit](#port-sysvinit), which also provides [`telinit`]{.idx}, `halt`, `reboot`,
[`poweroff`]{.idx}, [`shutdown`]{.idx} and `runlevel`. The consoles use [`agetty`]{.idx} and [`sulogin`]{.idx}, from
[util-linux](#port-util-linux).

The [runlevels]{.idx term="runlevel"} are:

| Runlevel | State |
|---|---|
| `3` | The running system |
| `S` | [Single-user]{.idx term="single-user mode"}: a root shell, no consoles and no desktop |
| `0` | Power off |
| `6` | Reboot |

The live medium and an installed machine use the same table, except on the serial port `ttyS0`: the live medium logs root
in there without a password, and an installed machine asks for a login.

## Configuration

### /etc/inittab

**[`/etc/inittab`]{.idx}** is the table init reads:

<!-- kfs:include fs/etc/inittab -->

Each line is `id:runlevels:action:process`. `inittab(5)` describes the format, and
[/etc/inittab](../../kdos/06-reference/configuration.md#etcinittab) lists what each entry starts.

When you add an entry:

- Write the program's full path. `/usr/local`, where the `kdos` commands are, is not on init's `PATH`.
- Use no shell syntax. Put a longer command in a script and name the script.

### /etc/init.d

The table calls these scripts:

- **`rcS`** mounts the filesystems, then runs every script named `NN_name.sh`, in the order of the numbers, and marks each on
  the [splash](../../kdos/06-reference/glossary.md#splash) as ok, skipped or failed.
- **`rcK`** stops the same services in reverse order at a shutdown. It leaves the firewall on.

A script without a number is never run by either. The order of a boot is in
[rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts).

## Usage

### Finding the runlevel

```bash
runlevel          # N 3: no previous runlevel, now 3
who -b            # when the machine started
```

### Applying an edit to /etc/inittab

Check that every program you name exists, then tell init to read the table again:

```bash
sudo telinit q
```

An entry whose program exits at once is started again. After ten times in two minutes init leaves it alone for five minutes.

After an update of the [sysvinit](#port-sysvinit) package, `sudo telinit u` makes process 1 run the new program.

### Single-user mode

Single-user mode asks for root's password, and the installer locks root unless you gave it one. Set it first:

```bash
sudo passwd root
```

Then choose a way in:

- **From the boot menu of an installed machine:** the `KDOS <version> (single user)` entry. All enabled services start before
  the shell.
- **From a running system:** the next command. It ends every session, the desktop included:

  ```bash
  sudo telinit S
  ```

- **Emergency mode:** press `E` on a menu entry, add `emergency` to the `cmdline:` line and press `F10`. The shell opens before
  any service starts, and nothing from `/etc/fstab` is mounted. Call `kdos` as `/usr/local/bin/kdos`.

Leave the shell to go on to runlevel 3. What to repair from there is on
[Recovering an unbootable system](recovering-an-unbootable-system.md).

### Shutting down and rebooting

From the session at the machine, no password is needed:

```bash
loginctl poweroff
loginctl reboot
```

From anywhere else, as root:

```bash
sudo poweroff
sudo reboot
```

At a text console, `Ctrl+Alt+Del` reboots. All of these stop the services cleanly; the order is in
[Shutdown](../../kdos/03-architecture/boot-and-init.md#shutdown).

### The recovery console

`tty2` always has a plain login, whatever happens to the desktop. Press `Ctrl+Alt+F2`, or `Alt+F2` at a text console.

## Tips

- An update keeps the `/etc/inittab` you edited and puts the new default beside it as `/etc/inittab.kdos-new`.
- Each console's setup messages, font and size among them, are in `/run/kdos-getty.<tty>.log`.
- `who -r` shows when init entered the runlevel, and the one before it.

## Troubleshooting

**The splash marks a stage failed.** Log in on `tty2` and read `/run/kdos-init.<name>.log`. `<name>` is the script's name
without its number and `.sh`. The file is gone at the next boot. For the other stages, see
[When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops).

**Single-user mode says `Cannot open access to console, the root account is locked`.** Press Enter, and the boot goes on. Set a
root password and try again.

**The log says init is `respawning too fast`.** The program of that entry exits at once. Run it by hand as root to see why, correct
the entry, and run `sudo telinit q`.

**`telinit` says `timeout opening/writing control channel /run/initctl`.** init does not read its requests any more, so `shutdown`,
`reboot` and `poweroff` do not work either. A `SIGUSR2` sent to init does this. Save your work and force a reboot, which stops no
service cleanly:

```bash
sync
sudo reboot -f
```

**The screen is black after the splash.** Log in on `tty2` and follow [Desktop troubleshooting](desktop-troubleshooting.md).

## Known gaps

- The live medium's serial console is a root shell with no password. See
  [Security](../../kdos/06-reference/known-gaps.md#security).

## See also

- [The console](../../kdos/03-architecture/boot-and-init.md#the-console)
- [Login and autologin](login-and-autologin.md) and [Writing a service](writing-a-service.md)
- [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 390.* Previous: [Part XVI. System administration](intro.md) · [Contents](../README.md) · Next: [391. Services](services.md)
