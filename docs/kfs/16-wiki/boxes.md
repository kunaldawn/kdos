# Boxes

A [box]{.idx} is a container that runs one application, or that you work in. KDOS uses boxes for
programs it does not build itself: each runs on its own Debian libraries, and still has an entry in the
menu, a command, and your files. Your own account runs them, with no root daemon.

| Kind | Made by | What it writes outside your home |
|---|---|---|
| Store box | `kdos app install`, built on this machine from the catalogue | Lost when the box is made again |
| Pack box | Importing a [pack](packs.md) | Kept, and can be copied with a snapshot |
| A box of your own | The Boxes application or `kdos-box create`, from any container image | Lost when the box is made again |
| An AppImage's box | [Opening the file](#an-appimage) | Lost when the box is made again |

**A box is not a wall around a program you do not trust.** By default it sees your whole home directory
and your network. Every command and setting is in
[kdos-appbox](../../kdos/04-programs/kdos-appbox.md).

## Installation

Everything that runs boxes is on the image, and no boxed application is:

| Part | Port |
|---|---|
| `kdos-box`, `kdos-appbox` and the catalogue | [kdos-appbox](#port-kdos-appbox) |
| `kdos app` | [kdos-tools](#port-kdos-tools) |
| The container engine | [podman](#port-podman), [distrobox](#port-distrobox) |
| The daemon behind pack boxes | [kdos-packd](#port-kdos-packd) |
| The **Boxes** application, and the **Boxes** page of System Settings | [kcm-kdos-boxes](#port-kcm-kdos-boxes) |
| The window an AppImage opens in | [kdos-appimage](#port-kdos-appimage) |
| Boxed applications in Discover | [kdos-discover](#port-kdos-discover) |

## Configuration

### Box profiles

A box's settings are its profile, `~/.config/kdos/boxes/<name>.conf`. Change it with `kdos-box profile`, or on
the **Boxes** page of System Settings. A box with no file has the defaults. The keys you are most likely to
want:

| Key | Values | Default | Sets |
|---|---|---|---|
| `title` | A line of text | none | The name you see |
| `home` | `shared`, `private` | `shared` | Your home, or one of its own |
| `network` | `host`, `private`, `none` | `host` | What network it has |
| `devices` | `shared`, `private` | `shared` | Whether it sees `/dev` |
| `render` | `auto`, `gpu`, `software` | `auto` | Who draws |
| `memory`, `cpus`, `pids` | `2G`, `1.5`, `200` | no limit | The most it may use |
| `autostop` | `30m`, `2h` | never | When it is stopped if it has no window |
| `grant` | See [below](#granting-a-box-more-of-the-desktop) | none | What it may do to the desktop |

All keys are in [Box profiles](../../kdos/04-programs/kdos-appbox.md#box-profiles).

### The favourites

Boxes of the applications in `~/.config/kdos/favorites` are started at login, so that they open fast.
Write one desktop id to a line. At most eight are started.

### Other files

| Path | Holds |
|---|---|
| [`/usr/share/kdos/appstore/catalogue`]{.idx} | The applications KDOS knows how to build |
| `/usr/share/kdos/appstore/bases` | The distributions `kdos-box bases` offers |
| `~/.local/share/kdos/boxes/<name>/` | What a pack box wrote, its snapshots, and a private home |
| `~/.cache/kdos-appbox/build-<row>.log` | The output of the last build |

## Usage

### Finding an application

```bash
kdos app list --all         # the whole catalogue
kdos app search image       # by name, category or description
kdos app info app.scribus   # one application, and its size
kdos app groups             # sets you can install by one name
kdos app list               # what is installed
```

### Installing an application

```bash
kdos app install app.scribus --dry-run   # what would be built
kdos app install app.scribus
```

No `sudo` is needed, because a box is yours alone. Discover does the same. An install needs the network.
The first one also builds the Debian base and a runtime that later ones share, so it takes longest. If
one of several fails, the others stay installed.

`kdos app install deb:<package>` makes a box of a Debian package the catalogue does not have.

### An AppImage

Double-click the file. **Try Once** runs it in a box that is deleted when it closes. **Install in a Box** keeps
it. At a prompt:

```bash
kdos-appbox throwaway ./Tool.AppImage
kdos app install appimage:./Tool.AppImage
kdos app remove appimage:<id>                    # the id is in `kdos-appbox appimage list`
```

Nobody has checked the file. It gets the internet, sound and the microphone, and a home directory of its own.
To update it, open the newer file. See [AppImages](../../kdos/04-programs/kdos-appbox.md#appimages).

### Launching

Use the menu, or type the program's own command:

```bash
scribus poster.sla
kdos app launch app.scribus     # by its id; installs it first if needed
kdos-appbox open report.pdf     # whatever opens the file, boxed or not
```

### Managing boxes

The [Boxes application](../../kdos/04-programs/kdos-settings.md#the-boxes-application) does this in a window.
At a prompt:

```bash
kdos-box list                        # every box, its state and its size
kdos-box enter app.scribus           # a shell in it, in a new window
kdos-box enter app.scribus ls /usr   # one command, in this terminal
kdos-box stop app.scribus
kdos-box start app.scribus
```

**Use `kdos-box stop`, not `podman stop`**, which can leave the box's programs running. The shell of a
box that starts for the first time can take a minute to appear. Set `KDOS_BOX_NOTERM=1` to get it in the
terminal you are in.

To remove a box:

| Command | Deletes |
|---|---|
| `kdos-box remove <name>` | The box, and what a store box or a box of your own wrote |
| `kdos-box remove <name> --purge` | Its settings and its image too, unless another box uses the image |
| `kdos-box remove <name> --purge --data` | And everything in `~/.local/share/kdos/boxes/<name>` |

A running box is refused. Stop it first, or add `--force`.

### Changing what a box may share

1. See every setting, and what enforces it:

   ```bash
   kdos-box profile app.scribus
   ```

   A line that starts with `!` names a setting that does not hold for this box.

2. Change what you want:

   ```bash
   kdos-box profile app.scribus home=private network=none
   ```

3. Make the box again when the command says that the change waits for it. **In a store box or a box of your
   own, this deletes what was written or installed outside your home directory:**

   ```bash
   kdos-box stop app.scribus
   kdos-box remove app.scribus
   ```

   The next launch makes an application's box again, with the new settings. Make a box of your own with
   `kdos-box create <name>`.

`title` and `accent` apply at once; `wayland`, `audio`, `x11`, `render` and `grant` at the next program
you start; `autostop` at the next check. The others need step 3.

A box with a `memory`, `cpus` or `pids` limit starts only from the desktop session, not from an SSH login
or a shell of root's.

### Granting a box more of the desktop

KWin refuses boxed programs anything that lets them watch or control other windows. To let one box
record the screen, for example:

```bash
kdos-box profile app.scribus grant=screencast
```

| Grant | Lets the box |
|---|---|
| `window-list` | See and act on every window |
| `fake-input` | Type and click in other windows |
| `screencast` | Record the screen without asking |
| `data-control` | Read and change the clipboard at any time |
| `layer-shell` | Draw panels and overlays |
| `output-management` | Change the screens' modes and layout |
| `dpms` | Turn the screens off and on |
| `plasma-shell` | Place its windows as the desktop does |
| `input-method` | Nothing at present |
| `secrets` | Use the password store |

Separate several with commas. `grant=` takes them all back. A program that is already open keeps what it
had, and `secrets` changes only after the box is stopped and started. A program that records the screen
through the desktop's own dialog needs no grant.

### Snapshots, clones and rollback

```bash
kdos-box snapshot app.scribus before-plugin      # a full copy of what the box wrote
kdos-box snapshots app.scribus
kdos-box stop app.scribus
kdos-box rollback app.scribus before-plugin
kdos-box snapshot-remove app.scribus before-plugin
```

Only pack boxes have snapshots. Files in your home directory are not in them. A rollback replaces what
the box holds now.

`kdos-box clone <name> <new>` makes a second box with the same software and settings. The work in a pack
box is copied too. What you installed in any other box is not, and a private home starts empty.

### A box of your own

Use one for another distribution's programs, for a program that needs glibc, or for a project's tools. Press
**New Box…** in the Boxes application, or type:

```bash
kdos-box bases                                   # what you can start from
kdos-box create work base=image:quay.io/fedora/fedora-toolbox:44 --wait
kdos-box install work gcc gdb                    # with the box's own package manager
kdos-box enter work
```

`bases` offers Debian 13, Ubuntu 26.04 LTS, Fedora 44, Arch Linux, openSUSE Tumbleweed and Alpine 3.24,
with the size of each download. Any other image works too. **KDOS does not check these images.** `--wait`
returns when the box is ready, and `--dry-run` only checks.

If the create fails, or you stop it with Ctrl-C, no box is left. If only the first start fails, the box
stays: run `kdos-box start work --wait` to try again.

To put one of its programs in the menu:

```bash
kdos-box apps work                               # what it has
kdos-box export work org.gnome.TextEditor
kdos-box unexport work org.gnome.TextEditor
```

An export also makes a command, `~/.local/bin/<command>@work`.

[`kdos-fetch-app`](../../kdos/04-programs/kdos-command.md#kdos-fetch-app-and-kdos-fetch-static) does all
of this for one program.

### Stopping idle boxes

A box runs until your last logout. To stop it sooner, give it a time:

```bash
kdos-box profile app.scribus autostop=30m
kdos-box gc --dry-run                            # what would stop now
```

Every ten minutes KDOS stops each box that has been up longer than that and has no window open.
To keep your boxes running after you log out, run `loginctl enable-linger`.

### Removing an application

```bash
kdos app remove app.scribus
```

This removes the box and the images nothing else uses. **What a store box's program wrote outside your
home directory goes with it.** Files in your home stay, and so does the box's profile. The Debian base
stays as well; with the last application, the command says how to delete it.

### Updating an application

```bash
kdos app list                 # `update` in the state column
kdos app update app.scribus
kdos app update --all
```

An update builds the application again, closes it, and makes its box again with its settings. Your files
in your home directory stay; **what the program wrote elsewhere is lost**. If the build fails, the old one
stays.

`kdos app list` cannot show that a publisher has a newer version of its own program, such as VSCodium. Name
the program to get its newest release.

### On the live medium

Boxed applications are kept in memory there and are gone at the restart, unless the medium has a
[persistence store](live-persistence.md). One that would not fit is refused. A box on a pack
[keeps less](packs.md#on-the-live-medium).

## Tips

- `touch ~/.config/kdos/a11y` lets the screen reader into every box. `KDOS_A11Y=1` does it for one
  launch.
- Inside a box, `$KDOS_BOX` holds its name.

## Troubleshooting

Start with `kdos doctor`, and with `kdos-appbox status`, which shows the state of every box.

A launch does nothing
: Start it from a terminal, with the engine's messages: `kdos-appbox -v run <command>`.

`<id>: <row> did not build`
: The reason is at the end of `~/.cache/kdos-appbox/build-<row>.log`: often no network, or no room.

`<id>: not enough room`
: A build needs about twice the size of what it adds. Free some space. On the live medium, set up a
  persistence store or install KDOS.

`<id>: the image built and the box did not`
: Podman's reason is above the line. Run `kdos app install <id>` again; nothing is built twice.

No box starts, and the engine exits 125
: [`newuidmap`]{.idx} or [`newgidmap`]{.idx} has lost its setuid bit. Put it back with
  `sudo chmod 4755 /usr/bin/newuidmap /usr/bin/newgidmap`.

`mkdir /var/lib/containers/storage: permission denied`
: See [Containers](containers.md#troubleshooting).

`<path>: cannot run on KDOS itself`
: The program needs glibc. Run it in [a box of your own](#a-box-of-your-own).

`kdos-packd is not running`
: Start it with `sudo service start packd`; pack boxes need it.

`<name> has nothing written to snapshot`
: It has written nothing yet.

`<name> is not a pack box`
: Only a pack box has snapshots or can be frozen.

The box stays `stopping`
: Run `kdos-box remove <name> --force`. What a store box wrote outside your home is lost.

## Known gaps

- [A box is not a security boundary against you](../../kdos/06-reference/known-gaps.md#a-box-is-not-a-security-boundary-against-you)
- [Boxes are measured by their processes, and their limits hold only in a login the user owns](../../kdos/06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)
- [A boxed application is given your location without being asked](../../kdos/06-reference/known-gaps.md#a-boxed-application-is-given-your-location-without-being-asked)
- [A catalogue change reaches an installed application only when it is updated](../../kdos/06-reference/known-gaps.md#a-catalogue-change-reaches-an-installed-application-only-when-it-is-updated)
- [An AppImage's limits](../../kdos/06-reference/known-gaps.md#an-appimages-limits)
- [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)
- [Creating a box shows no percentage, and a cancelled one keeps its download](../../kdos/06-reference/known-gaps.md#creating-a-box-shows-no-percentage-and-a-cancelled-one-keeps-its-download)

## See also

- [Applications](../../kdos/02-user-guide/applications.md): all the ways to get a program
- [kdos-appbox](../../kdos/04-programs/kdos-appbox.md): every command and setting
- [Packs and boxes](../../kdos/03-architecture/packs-and-boxes.md): how a box is put together
- [Packs](packs.md), [Containers](containers.md), [Updating](updating.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 440.* Previous: [439. Packs](packs.md) · [Contents](../README.md) · Next: [441. Containers](containers.md)
