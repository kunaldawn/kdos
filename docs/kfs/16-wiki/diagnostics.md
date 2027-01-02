# Diagnostics

Start here when something is wrong and you do not know what. Each command below answers one question.
[Logs](logs.md) says where messages are kept, and
[The kdos command](../../kdos/04-programs/kdos-command.md#diagnosis) has every option.

## Installation

The [`kdos`]{.idx term="kdos (command)"} command, `kpkg`, System Monitor, `htop`, `lsof`, `lsblk` and
`fastfetch` are on the image. `btop`, `bottom`, `procs`, `iotop`, `nvtop` and `strace` are ports to
install, one at a time:

```bash
sudo kdos update install btop
```

## Configuration

There is nothing to set up. The commands read three sets of data, and a variable names your own in
their place:

| Path | Read by | Variable |
|:--|:--|:--|
| [`/usr/share/kdos/reasons`]{.idx} | `kdos why`, `kdos explain`, `kdos oracle` | `KDOS_REASONS` |
| [`/usr/share/kdos/secdb.txt`]{.idx} | `kdos cve`: the fixes for known vulnerabilities | `KDOS_SECDB` |
| [`/usr/share/kdos/bundled.txt`]{.idx} | `kdos cve`: the libraries built into other programs | `KDOS_BUNDLED` |

## Usage

### A first look at a machine

```bash
kdos status              # what this machine is and what it runs
kdos doctor              # the faults KDOS is known to have
sudo kdos doctor         # also whether the shipped password is still in use
kdos hardware            # every device, its driver, and whether it works
kdos version --json      # the release, the slots, the kernel and the processor, for a script
```

Run `kdos doctor` in a terminal on the desktop, or it finds no session to check. Each line is one of:

| Mark | Means |
|---|---|
| `[ ok ]` | It passed |
| `[warn]` | Something is wrong. The line names the fix, where there is one |
| `[skip]` | It could not be checked here. This does not say that it is fine |

As root, ignore the warnings under `Containers`: boxes belong to your own account.

### Doctor's answer in a script

`kdos doctor` exits 1 when anything warned, and `--json` prints one record for each line:

```bash
kdos doctor >/dev/null || echo "kdos doctor found something"
kdos doctor --json | grep '"warn"'
```

### A report for a bug

```bash
sudo kdos report
```

This gathers the output of these commands and the ends of the logs into one file, and prints its path.
**Read the file before you send it to anyone.** It hides names and addresses, and cannot know every
secret.

For the release and the machine alone, open **About KDOS** and press **Copy Details**.

### What owns a file, and why it is that way

```bash
kdos why /etc/fonts/conf.d/56-noto-preferred.conf     # the package, and the reason
kdos why dbus                                         # the same for a port
kdos explain                                          # every recorded reason
kdos explain portal                                   # the ones that mention a word
```

`none — provided by fs/ or 10_bootstrap, or not installed` is the usual answer for a file of the base
system, which belongs to no package. You also get it for a file nothing installed.

### After an upgrade

```bash
sudo kdos restarts
```

This lists the programs that still run code an update replaced. A security fix does not protect them
until they restart. Restart each, or log out and in for the desktop's own. Without `sudo` you see only
your own programs. It exits 1 when there are any.

### Checking the installed files

```bash
kpkg check pipewire            # one package
sudo kpkg check --all          # all of them, which takes minutes
```

A line says what is wrong with a file: `missing`, `changed` or `mode`. It exits 1 if there is one.
`config` marks a file in `/etc` that somebody edited, and `unowned` a file no package claims. Neither
is a fault.

### Known vulnerabilities

```bash
kdos cve
kdos cve openssl
```

This compares the installed versions with the database on the image, with no network. It exits 1 when a
package is older than a known fix.

**A package counted as not in the database is unknown, not safe.** So is a kernel of a series that the
database does not cover. The kernel's count includes drivers KDOS does not build. The first line gives the database's date, and one older than 180 days is
flagged. A system update brings a newer one.

### A desktop that hiccups

1. Show the frame rate on the screen:

   ```bash
   qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect showfps
   ```

2. Move something, because a still screen draws no frames, and watch `top` while it stutters.
3. Take the display away:

   ```bash
   qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect showfps
   ```

`qdbus6 org.kde.KWin /KWin supportInformation` prints KWin's version, renderer, options, effects and
screens.

### Windows and launchers

```bash
kdos hey list               # every window: its number, application id, box and title
kdos hey run close 3        # act on one
kdos hey outputs            # the screens
kdos appid                  # OK or MISMATCH for each window
```

`MISMATCH` is a window whose application id matches no launcher. The Task Manager shows it as a second
icon.

### Processes and resources

Open **System Monitor**. Its **KDOS** page shows each box, the energy each application uses, and the
two [system slots](../../kdos/06-reference/glossary.md#root-slot). In a terminal, use `htop` or `btop`.
`sudo iotop` shows who is using the disk, and `strace` and `lsof` look into one process.

## Tips

- Most `kdos` commands exit 0 for nothing found, 1 for something found or failed, 2 for wrong usage,
  and 127 when a program they need is missing.
- `kdos status --bar` prints one line, for a status bar.
- `kdos doctor` checks the setuid bits of the lock screen's and the boxes' helpers. When one is lost,
  the lock screen refuses every password, or no box starts.

## Troubleshooting

**`there is no Plasma session to ask`.** `kdos hey` and `kdos appid` need a running desktop. Use
Konsole, or a login shell of the same user.

**`kdos doctor` warns that `WAYLAND_DISPLAY` names a socket that does not exist.** This shell belongs
to a session that has ended. Open a new one; see
[Desktop troubleshooting](desktop-troubleshooting.md).

**`kdos explain` prints `no reasons installed`, or `kdos cve` exits 2.** The data is missing. Run
`kpkg check kdos-tools`, and check the variables above.

**`lsblk` shows no filesystem type, label or UUID.** Run `sudo lsblk -f`.

**System Monitor cannot end another account's process.** It needs an administrator's password.
`sudo kill <pid>` does the same.

## Known gaps

- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)
- [`lsblk` shows a filesystem's type, label and UUID to root only](../../kdos/06-reference/known-gaps.md#lsblk-shows-a-filesystems-type-label-and-uuid-to-root-only)
- [`btop`'s GPU panel is empty on Intel graphics unless btop runs as root](../../kdos/06-reference/known-gaps.md#btops-gpu-panel-is-empty-on-intel-graphics-unless-btop-runs-as-root)

## See also

- [Diagnosing](../../kdos/02-user-guide/administration.md#diagnosing): the short guide
- [Vulnerability tracking](../../kdos/03-architecture/packaging.md#vulnerability-tracking): how `kdos cve` compares versions
- [When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops): which file explains each stage
- [System Monitor](../../kdos/04-programs/plasma-shell.md#system-monitor): the KDOS page
- [kpkg](kpkg.md), [Out of memory](out-of-memory.md), [Recovering an unbootable system](recovering-an-unbootable-system.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 451.* Previous: [450. Portals and screen sharing](portals-and-screen-sharing.md) · [Contents](../README.md) · Next: [452. Desktop troubleshooting](desktop-troubleshooting.md)
