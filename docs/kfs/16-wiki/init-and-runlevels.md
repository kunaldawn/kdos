# Init and runlevels

This page is for the moments when you need to deal with the program that starts everything else
on a KDOS machine: to see what state the system is in, to change what starts at boot, to get a
root shell for repairs, or to shut down from a terminal.

That program is [init]{.idx}. It runs as process 1, and every other program on the running
system is started by it or by something it started. KDOS uses the
System V init from the [sysvinit](../../kdos/06-reference/glossary.md#sysvinit) package. Init
reads one file, [`/etc/inittab`]{.idx}, which is a table of the programs to run. The table
also defines the [runlevels]{.idx term="runlevel"}. A
[runlevel](../../kdos/06-reference/glossary.md#runlevel) is a named state of the system, and it
tells init which entries of the table to run. The table gives these runlevels a meaning:

- `3` is the running system.
- `S` is [single-user]{.idx term="single-user mode"} mode: a root login on the console, and
  none of the consoles the table starts.
- `0` powers the machine off.
- `6` reboots it.

The tasks on this page are finding the current runlevel, reloading the table after an edit,
entering single-user and emergency mode, and shutting the machine down. Starting and stopping
individual services is on [Services](services.md).

Every command on this page runs on a running KDOS machine. Type it in a shell on a console, or in
the desktop's terminal.

## Installation

There is nothing to install. Init is part of every KDOS image, and it is never enabled or
disabled.

The pieces come from these ports and from the base filesystem. A
[port](../../kdos/06-reference/glossary.md#port) is the directory of build instructions for one
piece of software, and the base filesystem is the set of files the KDOS source tree keeps under
`fs/`.

- [sysvinit](#port-sysvinit) installs `init` and its other names, all in `/sbin`. They are
  [`telinit`]{.idx}, `halt` (also as `reboot` and [`poweroff`]{.idx}), [`shutdown`]{.idx}, `runlevel` and `killall5`.
  This is the part of the recipe that installs them:

<!-- kfs:include ports/core/base/sysvinit/build.sh lines=12-18 pin=af77623621f2 -->

- [util-linux](#port-util-linux) installs [`agetty`]{.idx}, which runs every console login. It also
  installs [`sulogin`]{.idx}, the single-user login.
- [kdos-tools](#port-kdos-tools) installs [`kdos-getty`]{.idx}, a second name of `ksvc`, the
  KDOS program that supervises services. The `tty2` entry of the table runs it first. It loads
  the console font and colours, and then starts `agetty`.
- The base filesystem supplies `/usr/local/sbin/kdos-dm`. The `tty1` entry runs it to start the
  display manager, SDDM, which is the graphical login screen. When SDDM cannot run, `kdos-dm`
  starts a password prompt instead. See [Login and autologin](login-and-autologin.md).
- [utmps](#port-utmps) keeps the login records init writes. See
  [Login records](../../kdos/03-architecture/boot-and-init.md#login-records).
- The base filesystem, `fs/` in the tree, supplies `/etc/inittab` and the scripts it names under
  [`/etc/init.d`]{.idx}: `rcS`, `rcK`, `killprocs`, `killpower` and `serial-getty`. The first bootstrap
  step copies them into the root. See [The file system](../03-bootstrap/000-file-system.md#copying-fs).

The live [medium](../../kdos/06-reference/glossary.md#medium), which is the USB stick or disc
image KDOS boots from, and an installed system run the same init with the same table. There is
one difference. The installer removes `--autologin root` from the serial console's entry in the
installed copy of `/etc/inittab`. An installed system therefore asks for a login on `ttyS0`, the
first serial port, where the live medium logs root in with no password.

## Configuration

### /etc/inittab

This file is the table init reads. Edit it when you want init to start a program of your own, or
to change one of the consoles. Here is the whole table as the image ships it, from
`fs/etc/inittab`:

<!-- kfs:include fs/etc/inittab -->

Each line is `id:runlevels:action:process`. The `id` is a short name for the entry. The
`runlevels` field lists the runlevels the entry belongs to. The `action` says how init treats
the entry, and the `process` is the command it runs.

Three other places go further:

- [/etc/inittab](../../kdos/06-reference/configuration.md#etcinittab) has a table of what each
  entry starts.
- [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts)
  explains the actions and the order of a boot.
- `inittab(5)`, the manual page sysvinit installs, is the format's reference.

### /etc/init.d/rcS

`rcS` is the script that brings the system up at boot. It is the `sysinit` entry of the table.
It first mounts the filesystems, and then it runs every numbered service script. These are the
files in `/etc/init.d` whose names have the form `NN_name.sh`, where `NN` is two digits. This is
the loop that runs them:

<!-- kfs:include fs/etc/init.d/rcS lines=192-232 pin=5e326058e8e1 -->

The [splash](../../kdos/06-reference/glossary.md#splash), the boot animation, shows a list of
boot stages, and each stage gets a mark. The mark comes from `stage_verdict`, a function defined
near the top of `rcS`:

- `fail` for a script that ended with a non-zero exit, which is how a program reports an error.
- `skip` for a script that printed a `[SKIP]` line and started no supervised service, which is
  a service `ksvc` watches and restarts.
- `ok` otherwise.

A failed stage also puts the last six lines of its log under the bar.

### /etc/init.d/rcK

`rcK` is the script that stops the services when the machine powers off or reboots. It is the
first entry of runlevels 0 and 6. It stops the same set of services in reverse order, and it
leaves the firewall loaded:

<!-- kfs:include fs/etc/init.d/rcK lines=41-62 pin=b1f33d37e9bd -->

### /etc/init.d/serial-getty

A serial console is a login over the machine's serial port, and a UART is the chip behind that
port. The serial console's entry in the table runs this wrapper. The wrapper sleeps when no UART
answers at `ttyS0`, where `agetty` would fail every time init restarted it:

<!-- kfs:include fs/etc/init.d/serial-getty -->

### The kernel command line

The [kernel command line]{.idx} is the line of options the boot menu hands to the kernel. Two words on it
change what init does at boot: `single` and `emergency`. The
[initramfs](../../kdos/06-reference/glossary.md#initramfs), the small archive the kernel runs
first to get the real system mounted, passes both on to init. Their meaning is in
[Command-line parameters KDOS reads](../../kdos/03-architecture/boot-and-init.md#command-line-parameters-kdos-reads).

## Usage

### Finding the runlevel

Use these two commands to learn which runlevel the system is in and when it booted.

1. Print the previous and the current runlevel:

   ```bash
   runlevel
   ```

   On a running system this prints `N 3`: no previous runlevel, and runlevel 3.

2. Print the time of the last boot from the login records `utmpd` keeps:

   ```bash
   who -b
   ```

   It prints a line such as `system boot  Oct 21 19:11`.

`who -r` prints the runlevel from the same records, with the time init entered it. The line looks
like `run-level 3  Oct 21 19:11  last=S`. `who` shows the `N` of "no previous runlevel" as `S`.
After a change of runlevel the line names the new one, and `last=` names the one before it.

`runlevel` reads the records too. If they hold no runlevel, it answers from `/run/runlevel`,
the one-character file init writes at every change of runlevel.

### Applying an edit to /etc/inittab

Init reads the table when it starts, so it does not see an edit until you tell it to read the
file again.

1. Edit `/etc/inittab` as root.
2. Tell init to read it again:

   ```bash
   sudo telinit q
   ```

Before you reload, check that every program a new entry names exists. Init restarts an entry
whose program exits at once. When the entry has respawned ten times in two minutes, init leaves
it alone for five minutes.

After an upgrade of the [sysvinit](#port-sysvinit) package, the running init is still the old
program. This command makes it re-execute itself, so that process 1 runs the new binary:

```bash
sudo telinit u
```

### Single-user mode

Single-user mode is a root shell for system maintenance. It runs `sulogin -p` on the console.
`sulogin` asks for root's password and opens a root login shell. That shell has `/usr/local/bin`
on its `PATH`, the list of directories searched for commands, so `kdos` works by name.
Single-user mode starts no consoles and no desktop. Leaving the shell continues to runlevel 3.

`sulogin` refuses to open a shell while root's password is locked. The installer leaves root
locked unless it was asked to set a root password. Set one first:

```bash
sudo passwd root
```

Then choose one of three ways in:

1. **From the boot menu, on an installed system.** Pick the `KDOS <version> (single user)` entry. `rcS` runs
   as on every boot, so every enabled service starts, and `sulogin` runs after it. The live medium's
   menu has no such entry: its entries are `KDOS Live`, `KDOS Live (screen reader)`,
   `KDOS Live (clean session)`, `KDOS Live (verbose)` and the memory test.
2. **From a running system.** This ends every console, the desktop session on `tty1` and the
   serial console with them:

   ```bash
   sudo telinit S
   ```

   init prints `INIT: Sending processes configured via /etc/inittab the TERM signal`, then the
   `KILL` one, and `sulogin` asks
   `Enter root password for system maintenance (or press Control-D to continue):`. A wrong
   password gets `Login incorrect` and the same question again.

3. **Emergency mode.** In the boot menu, press `E` on an entry, add the word `emergency` to the
   kernel command line and boot it. The initramfs stops the splash, and `sulogin` then runs
   before `rcS`, on the screen and on the serial line. Because `rcS` has not run, only the mounts
   the initramfs handed over exist, and nothing from `/etc/fstab` is mounted. This shell keeps
   init's `PATH`, so call `kdos` as `/usr/local/bin/kdos`.

Every way in is described in
[Single-user and emergency mode](../../kdos/03-architecture/boot-and-init.md#single-user-and-emergency-mode).

### Shutting down and rebooting

There are three ways to power off or reboot, and all of them end on the same path through init.

1. From a shell, as root, any of these asks init for runlevel 0 (power off) or 6 (reboot):

   ```bash
   sudo poweroff
   sudo reboot
   sudo shutdown -h now
   sudo shutdown -r now
   ```

2. Without `sudo`, from the session at the machine, ask
   [elogind](../../kdos/06-reference/glossary.md#elogind), the login manager. polkit, the service
   that decides which privileged actions a user may take, allows this for the active session.
   elogind runs `/sbin/poweroff` or `/sbin/reboot`, which take the same runlevel path:

   ```bash
   loginctl poweroff
   loginctl reboot
   ```

   The Leave buttons of the Application Launcher and the logout screen send the same request.

3. At a text console, `Ctrl+Alt+Del` runs `shutdown -r now`, the `ca` entry of the table.

What happens between the request and the power going off, entry by entry, is in
[Shutdown](../../kdos/03-architecture/boot-and-init.md#shutdown).

### The recovery console

The recovery console is where you log in when the desktop does not come up. `tty2`, the second
text console, always has a plain `agetty` login with no automatic login, whatever happens on
`tty1`. Press `Ctrl+Alt+F2` (`Alt+F2` at a text console) and log in there.

## Tips

- `kdos why /etc/inittab` reports `package  (none — provided by fs/ or 10_bootstrap, or not installed)`.
  The file comes from the base filesystem, so no package upgrade replaces an edit to it.
- Every process field in the table is free of shell metacharacters, the characters a shell treats
  specially. Init therefore executes each one directly rather than through `/bin/sh -c`. Keep an
  added entry the same way, or put the command in a script and name the script.
- init hands its children `PATH=/sbin:/usr/sbin:/bin:/usr/bin`, which does not include
  `/usr/local`, where the `kdos` commands live. `rcS` and `rcK` set a longer one for the
  services, but an entry of your own in `/etc/inittab` gets init's. Name a program under
  `/usr/local` by its full path.
- A script in `/etc/init.d` without the `NN_` prefix, such as `serial-getty`, is never run by `rcS`
  or `rcK`. That is the place for a helper an `inittab` entry calls.
- Each console's `kdos-getty` appends its messages to `/run/kdos-getty.<tty>.log`, such as
  `/run/kdos-getty.tty1.log`. The file exists for `tty1` and `tty2` on every boot. These are
  the lines it holds:
  - `kdos-getty: tty1 winsize -> <columns>x<rows>`, or a line like it, is written when
    `kdos-getty` sets the terminal's size to the grid the console font produced. It is not an
    error.
  - `cannot exec … — falling back` means the program the entry names could not be run and a plain
    `agetty` took its place.
  - `waiting for tty2 to be on screen` is written while `kdos-getty` waits for the terminal to be
    shown for the first time. `tty2` waits for `Ctrl+Alt+F2`; its prompt is drawn only then.
  - The rest say how the console setup went: whether the console takeover was seen,
    `font 16x32 after <n> tries` or the size the font stayed at, and the exit status of `setvtrgb`
    and `loadkeys`. The tools' own error messages are discarded; their outcome is what the log
    keeps.

## Troubleshooting

**The splash stops on a stage and marks it failed.** The stage is named after the service script in
capitals. Log in on `tty2` and read the script's output from that boot. `<name>` is the
script's file name without its `NN_` prefix and its `.sh` ending:

```bash
cat /run/kdos-init.<name>.log
```

The table in [When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops)
says where to look for every other stage. The files under `/run` are gone after the next reboot.

**Single-user mode prints "Cannot open access to console, the root account is locked".** Root has no
password. Press Enter, and init continues to runlevel 3. Set a root password with
`sudo passwd root` and try again.

**The system log shows init "respawning too fast" for an entry.** The program the entry names exits
at once. Run the entry's process field by hand as root to see why. Then correct the entry and run
`sudo telinit q`.

**`telinit` reports `timeout opening/writing control channel /run/initctl`.** init is not reading
its request channel. `shutdown`, `reboot` and `poweroff` go through the same channel, so they
cannot reach init either. A `SIGUSR2` signal sent to init closes the channel for the rest of the
boot. Save your work, then write pending data to disk and force a reboot:

```bash
sync
sudo reboot -f
```

`-f` calls the kernel's reboot directly and skips `rcK`, so no service stops cleanly.

**The screen is black after the splash.** The session did not start. Log in on `tty2` and follow
[Desktop troubleshooting](desktop-troubleshooting.md). `kdos doctor` checks the session's
processes.

## Known gaps

- The live image's serial console is a root shell with no password: see
  [Security](../../kdos/06-reference/known-gaps.md#security)

## See also

- [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts): how a boot runs, from init to the login
- [Shutdown](../../kdos/03-architecture/boot-and-init.md#shutdown): every step from the request to the power going off
- [/etc/inittab](../../kdos/06-reference/configuration.md#etcinittab): each entry and what it starts
- [The console](../../kdos/03-architecture/boot-and-init.md#the-console): `kdos-getty` and the console font
- [Services](services.md), [Writing a service](writing-a-service.md), [Logs](logs.md),
  [The initramfs and the rescue shell](initramfs-and-rescue.md), [Login and autologin](login-and-autologin.md),
  [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 385.* Previous: [Part XVI. System administration](intro.md) · [Contents](../README.md) · Next: [386. Services](services.md)
