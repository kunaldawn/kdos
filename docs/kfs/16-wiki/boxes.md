# Boxes

This page is for anyone who installs applications from the KDOS catalogue or wants a separate
working environment on their machine.

A [box]{.idx} is a container that one graphical application, or one working environment, runs in.
A container is a group of processes that the kernel gives its own view of the filesystem, so the
application sees its own system files instead of the host's. On KDOS a box is a rootless Podman
container. Podman is the container engine, the program that creates and runs containers, and
rootless means your own account runs the container, with no root daemon.

Applications KDOS does not compile itself are listed in a catalogue, and each one runs in a box of
its own, named after it. A boxed application still looks native: it has a [launcher]{.idx} in the
menu, a command on the `PATH` (the list of directories your shell searches for commands), and
files open in it.

This page names three kinds of box:

- A *store box* is created from a container image that was built on your machine from the
  catalogue. A container image is the packaged set of files a container starts from. This is the
  kind `kdos app install` makes.
- A *pack box* is created over mounted packs plus a writable layer. Packs are described in
  [Packs](packs.md).
- A box you create yourself from any other container image is a working environment that is not
  tied to one application. [A box of your own](#a-box-of-your-own) shows how to make one.

This page covers:

- installing and removing a catalogue application, and launching it;
- managing its box;
- changing what a box may share with the host;
- taking and restoring snapshots;
- making a box of your own to work in.

Carrying applications to another machine is [Packs](packs.md). Using Podman directly, or
distrobox, a tool that sets up a Podman container to share your home directory and desktop, is
[Containers](containers.md).

## Installation

Boxes are part of KDOS already, so there is nothing to install by hand. These are the pieces that
make them work, each named by its port (the KDOS package that provides it):

- [kdos-appbox](#port-kdos-appbox) installs `/usr/local/bin/kdos-appbox`. It also installs
  `kdos-box` and `xdg-open` as links to that program, and the catalogue,
  [`/usr/share/kdos/appstore/catalogue`]{.idx}. It depends on [podman](#port-podman),
  [distrobox](#port-distrobox), [xdg-dbus-proxy](#port-xdg-dbus-proxy),
  [kdos-boxsock](#port-kdos-boxsock), [kdos-boxinit](#port-kdos-boxinit),
  [shared-mime-info](#port-shared-mime-info) and [xdg-utils](#port-xdg-utils).
- `kdos app`, the everyday command, is in [kdos-tools](#port-kdos-tools). Every verb of it that
  builds, removes, exports or imports runs `kdos-appbox`.
- [kdos-boxinit](#port-kdos-boxinit) is process 1 (the init, the first process started) inside a
  box made from packs.
- [kdos-boxsock](#port-kdos-boxsock) holds each box's own Wayland socket, the connection a
  program uses to show windows on the desktop. The socket is tagged so that KWin, the program
  that draws and manages windows, knows which box a window comes from.
- [kdos-packd](#port-kdos-packd), the service `packd`, mounts and composes the packs a pack box is
  made of; see [Packs](packs.md).
- [kcm-kdos-boxes](#port-kcm-kdos-boxes) is the **Boxes** page of System Settings, and
  [kdos-discover](#port-kdos-discover) lists and installs boxed applications in Discover, the
  graphical software centre.

Two things run on their own once you log in:

- At login, the session wrapper (`/usr/local/lib/kdos/session-common.sh`) starts the boxes
  behind your favourite launchers in advance, so their first launch is fast.
- Every ten minutes the user service `timers` stops any box that has run past its profile's
  `autostop` time with no window open. A user service is a background program that runs under
  your own account while you are logged in.

The KDOS image carries the catalogue but no boxed application. Each one is built on the machine
that asks for it, which needs the network. A box built from a container image needs no system
service; a box made from packs needs `packd`.

## Configuration

The catalogue ships with KDOS, and the commands under [Usage](#usage) write a box's profile for
you. This section says where each setting lives, for when you want to read or change one by hand.

### The catalogue

`/usr/share/kdos/appstore/catalogue` lists every application KDOS knows how to build. Each
application is a row. The row names its parent row (the runtime it is built on, a layer of
libraries that is stored once however many applications are built on it) and the Debian packages
it adds. `kdos app`, Discover's KDOS backend and the installer all read this one file.

Two lines of the file fix the date everything is built from. The `snapshot` line pins the Debian
archive date the packages come from. The `image base` line pins the Debian image of the same date
that the base is built on:

<!-- kfs:include src/system/kdos-appbox/catalogue lines=34-46 pin=6095bbf66842 -->

<!-- kfs:include src/system/kdos-appbox/catalogue lines=221-223 pin=cd25091603ba -->

An application row and its description, as an example:

<!-- kfs:include src/system/kdos-appbox/catalogue lines=565-565 pin=d92f7d53bf6d -->

<!-- kfs:include src/system/kdos-appbox/catalogue lines=880-880 pin=27d64783c680 -->

The format of every line kind is in
[The catalogue file](../../kdos/04-programs/kdos-appbox.md#the-catalogue-file).
The environment variable `KDOS_CATALOGUE` names another catalogue to read instead.

### Box profiles

A box's settings are called its *profile*. They are in `~/.config/kdos/boxes/<name>.conf`, as
flat `key = value` lines. KDOS ships no profile files. `kdos-box create` and
`kdos-box profile <name> key=value` write one with every key spelled out, and a box with no file
behaves as one with the defaults.

The main keys say:

- what the box shares with the host: `home`, `network`, `ipc`, `devices`, `processes`;
- what it may reach: `wayland`, `x11`, `audio`, `gpu`, `render`, `grant`;
- what it may use: `memory`, `cpus`, `pids`;
- how it runs and is presented: `persistence`, `init`, `export`, `accent`, `autostop`.

Every key, its default and what enforces it are in
[Box profiles](../../kdos/04-programs/kdos-appbox.md#box-profiles) and
[the box profile file](../../kdos/06-reference/configuration.md#configkdosboxesnameconf).
KWin reads the same file for the box's `grant` line.

### What the session starts

Three things happen to boxes without you asking: a warmup at login, a sweep of idle boxes while
you are logged in, and two scripts when a session of Plasma, the KDOS desktop, ends.

**At login.** The *warmup* is the pre-starting of your favourite boxes. The session wrapper's
`kdos_session_boxes` function, in `/usr/local/lib/kdos/session-common.sh`, starts it in the
background, once at every login:

<!-- kfs:include fs/usr/local/lib/kdos/session-common.sh lines=165-168 pin=c05799d7b245 -->

**While you are logged in.** The idle sweep is a row of the per-user timers,
`/etc/kdos/user-services/timers.d/40-box-gc.timer`. The user service `timers` runs it from your
first login to your last logout:

<!-- kfs:include fs/etc/kdos/user-services/timers.d/40-box-gc.timer -->

**At the end of a session.** At the end of each Plasma session, Plasma runs the scripts under
`/usr/share/kdos/xdg/plasma-workspace/shutdown/` in name order. Two of them concern boxes, and
run in this order:

1. `kdos-boxes.sh` records the running boxes and the boxed applications that were open. It does
   this before the sweep below stops any box, so that when Plasma is set to restore the previous
   session, the next login starts them again.
2. `kdos.sh` runs the sweep once more as `kdos-box gc --session-end`, stopping every box past its
   `autostop` time.

Every container of yours stops at your last logout, together with your user services, unless
your account lingers (`loginctl enable-linger`), which keeps an account's services running while
it has no login.

The warmup starts up to eight boxes. They are the ones behind the entries of
`~/.config/kdos/favorites`, in the order listed. The skeleton of that file,
`fs/etc/skel/.config/kdos/favorites`, describes the format:

<!-- kfs:include fs/etc/skel/.config/kdos/favorites lines=11-20 pin=7470f264d707 -->

### Other files

| Path | What |
|---|---|
| `~/.local/share/kdos/boxes/<name>/` | A pack box's writable layer (`upper`), its snapshots, and a private home |
| `~/.local/share/kdos/alien-apps` (`$XDG_DATA_HOME/kdos/alien-apps` when that is set), `/usr/share/kdos/alien-apps` | The tables that map an application's command to its box |
| `~/.local/share/applications/` | The launchers the regeneration writes, each marked `X-KDOS-Alien=true` |
| `~/.config/kdos/a11y` | When it exists, boxes are started with accessibility on |
| `$XDG_RUNTIME_DIR/kdos-appbox.trace` | How long each stage of the last launches took |

The rest are in [Files and variables](../../kdos/04-programs/kdos-appbox.md#files-and-variables).

## Usage

Two commands do the work on this page. `kdos app` is for catalogue applications: finding,
installing, updating and removing them. `kdos-box` is for the boxes themselves: listing, entering,
stopping and configuring them.

### Finding an application

These commands look things up and change nothing:

```bash
kdos app list --all            # the whole catalogue
kdos app search panorama       # by id, name, category or tagline
kdos app info app.hugin        # one entry, its label, its state and its size estimate
kdos app groups                # the named groups install takes in place of an id
kdos app list                  # what is installed
```

`kdos app groups` names the catalogue's groups of boxed applications. The ports KDOS compiles
are grouped too, and `kdos update groups` lists those groups. A group that appears in both lists
is one group with the same title in both: the catalogue holds its boxed half, and the ports are
the other half. See
[Groups](../../kdos/02-user-guide/applications.md#groups) and
[Installing software](updating.md#installing-software).

What the other commands print:

- `kdos app list --all` prints a table with one row per application and data pack. Its columns
  are id, category, state, estimated size, the label Discover gives the row, and tagline. The
  label is `Box app`, or `Box app · Proprietary` for one its vendor's licence governs.
- `kdos app info app.hugin` names the runtime row the application is `built on` (here `rt-gtk`,
  the GTK runtime).
- `kdos app list` on a fresh machine answers ``nothing installed — `kdos app list --all` ``.

### Installing an application

An install builds the application on your machine and then makes its box. The steps below use
Hugin, whose catalogue id is `app.hugin`.

1. Preview what would be built. This prints the `Containerfile` (the image recipe) of each image
   in the stack, under `--- kdos/base`, `--- kdos/rt-gtk` and `--- kdos/app.hugin`, and builds
   nothing:

   ```bash
   kdos app install app.hugin --dry-run
   ```

   The shipped catalogue pins the Debian archive date (`snapshot = 20261123T000000Z`) and the
   base image of the same date (`image base debian:trixie-20261123-slim`), so the dry run prints
   the build files without running anything.

   With `snapshot = auto` instead, the date is read by running the base image, which is pulled
   first when it is not in your image store. That can fail in two ways: the run fails (no
   network, or podman cannot start a container), or the image's sources file carries no snapshot
   line. In either case the dry run and the install both warn
   `could not read the snapshot date out of <image> — building against the live archive, which is not reproducible`
   and build unpinned.

2. Install it, by id or by group. This builds a stack of images on this machine, one per catalogue
   row: `kdos/base`, then the runtime, then the application. An image already built is skipped
   while it is current, meaning the catalogue still describes it as it was built. A KDOS update
   whose catalogue changes the base or a runtime makes that image out of date: the install prints
   `kdos/<row> is out of date and is built again`, builds it and every image above it, and needs
   the room for them. It then offers each image it replaced to `podman rmi`, which keeps one an
   installed application still uses:

   ```bash
   kdos app install app.hugin
   ```

3. Read the result. Progress is one line per step (`==> building kdos/app.hugin`). The exit
   status, the number a command hands back when it ends, is the number of applications that
   failed.

Once the images are built, the install creates the box with
`kdos-box create <id> base=image:kdos/<id>`. This uses the image already in your store without
asking a registry (a server that hosts container images). The install then writes the
application's launchers.

If creating the box fails, the install prints `<id>: the image built and the box did not`, makes
no launcher, and keeps the images. To recover:

- run `kdos app install <id>` again, which skips those images while they are current and tries the
  box again;
- or run `kdos-box remove <id>`, which deletes the profile the failed attempt left.

See [install and uninstall](../../kdos/04-programs/kdos-appbox.md#install-and-uninstall).

An installed application can also be turned into packs. `kdos app export` packs built images
into a set, and importing that set, as [Packs](packs.md) shows, creates a box on the packs.

### Launching

Every installed application is a launcher in the menu and a command you can type:

```bash
hugin shots.pto                        # the shim on the PATH
kdos app launch app.hugin              # installs first if it must
kdos-appbox run hugin shots.pto        # the launch path itself
kdos-appbox open report.pdf            # whatever handles the file, boxed or native
```

The *shim* in the first line is a link named after the application that points at
`/usr/local/bin/kdos-appbox`, which is what makes a boxed application an ordinary command.

A launch starts the box if it is stopped. For a pack box it first assembles the box's root
filesystem from its packs.

### Managing boxes

These commands list your boxes, open a shell in one, and stop, start or remove one:

```bash
kdos-box list                          # every box: base, state, persistence, disk use, accent
kdos-box enter app.hugin               # a shell inside it, in a new terminal window
kdos-box enter app.hugin ls /usr/bin   # one command, in place
kdos-box stop app.hugin                # hang up its shells, SIGTERM to it and its apps, 10 seconds, then SIGKILL
kdos-box start app.hugin
kdos-box remove app.hugin              # the profile and ~/.local/share/kdos/boxes/<name> stay
```

`kdos-box list` prints one row per box under `BOX BASE STATE PERSIST DISK ACCENT`. A box whose
profile exists but whose container does not is shown as `not created`. A box with no accent shows
`none`.

#### Stopping a box

`kdos-box stop` does not use `podman stop`. A box that shares the host's process table, which a
store box does when its profile says `processes = shared`, may have no control group of its own (a
control group is the kernel's way of tracking a set of processes together). `podman stop` would
then signal only the box's init and leave its applications running.

`kdos-box stop` instead works in three steps. SIGTERM is the signal that asks a program to exit,
and SIGKILL is the one that ends it without asking:

1. It hangs up the box's shells (a `kdos-box enter` or `distrobox enter`), so they end at once.
2. It sends SIGTERM to the applications the box's launches started, to every launch still waiting
   for the box, and to the box's init.
3. It sends SIGKILL to anything still running after ten seconds, including whatever a dead init
   left behind.

It returns once nothing of the box holds its storage, so the box can be started again at once. See
[kdos-box](../../kdos/04-programs/kdos-appbox.md#kdos-box).

#### Removing a box

`kdos-box remove <name>` runs `podman rm` without `-f`, so it refuses a running box: stop the box
first. What it prints tells you what happened:

| Situation | Output | Exit status |
|---|---|---|
| Removed | `<name> removed — its profile is kept in ~/.config/kdos/boxes/<name>.conf`, then `and its writable layer, snapshots and home in ~/.local/share/kdos/boxes/<name>` when that directory exists | 0 |
| Podman refused, such as a running box | `<name> was not removed: <podman's reason>`, with any container id replaced by the box's name, and, without `--force`, a reminder that a running box needs `kdos-box stop` first; nothing is changed | podman's |
| No container, profile kept by an earlier remove | ``<name> has no container; its profile is kept in …; `kdos-box remove <name> --purge` deletes it`` | 0 |
| No container, profile never kept (such as after a failed `create`) | `<name> had no container — its profile is removed` | 0 |
| No container and no profile | `there is no box named <name>` | 1 |

Only a pack box has a directory under `~/.local/share/kdos/boxes/`. A store box's writes were
inside its container and go with it. Once the container is gone, a remove also deletes the menu
entries `kdos-box export` made for the box and releases any packs composed for it.

Two options change what it does:

- `--force` (`kdos-box remove app.hugin --force`) runs the stop sequence first and adds `-f` to
  `podman rm`, so a running box is removed too.
- `--purge` deletes the profile as well. It also runs `podman rmi` on an `image:` base that no
  other box's profile names, and says whether the image was released or why it was kept.

#### Entering a box

Entering a box gives you a shell inside it. How `kdos-box enter <box>` with no command behaves
depends on where you run it:

- typed at a shell in a terminal, it opens a new window of Konsole, the terminal program, in the
  box's accent colours;
- run as a terminal's own program (`konsole -e kdos-box enter <box>`), it runs in that terminal
  and titles its tab `<box> — KDOS box`;
- with `KDOS_BOX_NOTERM` set to anything, it runs in the current terminal.

The window opens at once, and the shell in it waits for the box to finish starting, for up to 120
seconds (`KDOS_BOX_SETUP_WAIT=<seconds>` changes this). A box that was set up before, including
after a reboot, is ready in about half a second. If the box is still not ready after 3 seconds,
one line says why:

- `kdos-box: setting up <box> for its first use; this can take a minute` for a box starting for
  the first time;
- `kdos-box: waiting for <box> to start` for one that has started before.

The wait can end without a ready box in two ways:

- If the wait runs out, the message names `podman logs <box>`, and the box's own window waits for
  Enter before it closes.
- A `kdos-box stop <box>` during the wait ends it with
  `kdos-box: <box> was stopped before it was ready` and exit status 1. The `kdos-box enter` you
  typed prints the same line and exits 1 once the window closes.

The box counts as ready when its log since its last start holds `container_setup_done`. The
details are in [the launch path](../../kdos/04-programs/kdos-appbox.md#the-launch-path), step 8.

Inside a box, the variable `KDOS_BOX` holds the box's name.

### Changing what a box may share

A box's profile decides what it shares with the rest of your system, such as your home directory
and the network. You read and change it with `kdos-box profile`:

1. Print the profile. Each key is shown beside the mechanism that enforces it, and a `!` line
   marks a setting it cannot deliver:

   ```bash
   kdos-box profile app.hugin
   ```

2. Set keys:

   ```bash
   kdos-box profile app.hugin home=private network=private
   ```

   What it answers depends on the box:

   - For a box that has a container it answers `<name>: written`, reminds you that namespaces
     (the kernel's separate views of things such as the network or the process list) and volumes
     (directories shared into the box) apply at create time, and prints the profile again.
   - For one with no container yet it says the profile applies when the box is created.

   `autostop=30m` is stored as `autostop=1800s`. A value its key does not take, such as
   `network=maybe`, is refused with one line ending `nothing was written`, and none of the keys
   on that command line is written.

3. Recreate the box when the key needs it. Namespaces and shared directories are set when a box
   is created. For those keys, stop and remove the box, then launch the application again:

   ```bash
   kdos-box stop app.hugin
   kdos-box remove app.hugin
   ```

   The launch creates the box from the kept profile, with an empty writable layer. A pack box is
   created over its packs. A store box, the kind `kdos app install` makes, is created over its
   local image `kdos/<id>`. `kdos app install` is needed only when that image is gone; it skips
   the images still built and current, and creates the box over them.

A pack box and a store box take the same keys. Some details of how the keys are applied:

- A pack box and a store box are both created by `podman create`. It is given `memory`, `cpus`
  and `pids` as `--memory`, `--cpus` and `--pids-limit`, and `network=none` as `--network none`,
  a namespace with no interface.
- A box made from somebody else's image, such as the one in
  [A box of your own](#a-box-of-your-own), is created by `distrobox create`, which passes the
  same flags on to podman. On that kind of box a `memory` or `cpus` value made of anything but
  letters, digits and dots is refused with a warning and not applied.
- On every kind the limits are passed to podman, and the kernel enforces them when the box
  starts in a login the user owns: the graphical session, or the session of the user's services.
  A [cgroup]{.idx} (control group) limit needs a cgroup the user may write, and elogind, the
  service that tracks logins, hands the user those logins' cgroups. A box with a limit does not
  start from a login of root's (see
  [Boxes are measured by their processes](../../kdos/06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)).

See [Box profiles](../../kdos/04-programs/kdos-appbox.md#box-profiles) and
[memory and grants](../../kdos/04-programs/kdos-appbox.md#memory-and-grants).

### Granting a box more of the desktop

A grant lets a boxed program do something on the desktop that boxes are refused by default, such
as record the screen.

A box's programs reach KWin, the compositor (the program that draws and manages windows),
through a socket tagged with the box's security context. KWin refuses them anything that would
let them watch or control the rest of the desktop, unless the profile grants it by name. What it
refuses is:

- the window list;
- typing into other windows;
- screen capture;
- clipboard managers;
- panels and overlays;
- screen configuration and power;
- the Plasma shell surface.

You grant one of these with the `grant` key:

```bash
kdos-box profile app.hugin grant=screencast
```

| Grant | What the box may then do |
|---|---|
| `window-list` | List and act on every window |
| `fake-input` | Type and click into other windows |
| `screencast` | Record the screen without asking |
| `data-control` | Read and set the clipboard at any time |
| `layer-shell` | Draw panels and overlays |
| `output-management` | Change the screens' modes and layout |
| `dpms` | Switch the screens off and on |
| `plasma-shell` | Place its windows as the Plasma shell does |
| `input-method` | Accepted, but opens nothing: KWin keeps the input-method interfaces for the input method it starts |
| `secrets` | Reach the password store (`org.freedesktop.secrets`) on the box's bus |

Several grants are separated by commas or spaces.

When a change takes effect depends on the grant:

- KWin reads a box's profile once per program that connects. A change therefore reaches the
  box's next program, and one already running keeps what it had.
- `secrets` is enforced by the box's D-Bus proxy instead. D-Bus is the message bus desktop
  programs use to talk to each other, and the proxy filters what a box may reach on it. The
  proxy reads the grant when it starts, at the box's first launch, so a change to it reaches the
  box after its next stop and start.

A screen capture through the desktop portal, the desktop service a program asks for access to
things outside itself, needs no grant: the portal asks you. See
[Granting a box past the allowlist](../../kdos/03-architecture/security-model.md#granting-a-box-past-the-allowlist).

### Snapshots, clones and rollback

Snapshots let you save a box's state before a risky change and go back to it. They work on a
pack box's writable layer, under `~/.local/share/kdos/boxes/<name>/`. The example below is a box
imported from a set, which is named after its pack.

`snapshot` refuses in two cases:

- A box built from a container image, such as a store box, keeps its writes inside Podman's own
  store, which snapshots cannot reach: `snapshot` refuses, and `clone` makes the new box on the
  same image without copying any work.
- A pack box on the live medium keeps its writes on a temporary filesystem, and `snapshot`
  refuses there too.

```bash
kdos-box snapshot app.scribus before-plugin    # a full copy of the writable layer, tagged
kdos-box snapshots app.scribus                 # list them, with sizes
kdos-box stop app.scribus
kdos-box rollback app.scribus before-plugin    # refused while the box runs
kdos-box clone app.scribus scribus-test        # a new box on the same base, the work copied
```

A snapshot takes as much disk space as the box has written. Without a tag it is named by the UTC
time.

### A box of your own

A box made from a container image can be a general working environment, not tied to one
application. One example is a different distribution to build or test software in. The steps
below make a box named `scratch` from an Alpine image:

1. Create it. An `image:` base not yet in your image store is pulled from a registry over the
   network, with a line saying the content is unsigned. One already stored is used as it is:

   ```bash
   kdos-box create scratch base=image:docker.io/library/alpine:latest
   ```

   distrobox reports `Distrobox 'scratch' successfully created.`, and the command ends with
   `scratch created` and the new profile. `kdos-box list` then shows the box `created`.

2. Enter it. With a command it runs in place, which is also how to check it:

   ```bash
   kdos-box enter scratch
   kdos-box enter scratch cat /etc/alpine-release
   ```

3. Put one of its graphical programs in the menu, as `<app> (scratch)`:

   ```bash
   kdos-box apps scratch
   kdos-box export scratch <desktop-id>
   ```

   `kdos-box apps` lists the desktop ids (the names of the menu entries) in the box's
   `/usr/share/applications`. It prints nothing for an image, such as Alpine's, that has none.

   `export` starts the box and reads the entry's `Exec`, `Name`, `Icon` and `StartupWMClass`. An
   id that is not itself a program name, such as `org.gnome.TextEditor`, therefore runs the
   program its entry names. A word that names no entry is taken as a command. It is refused when
   the box has no such command, and otherwise exported as a terminal launcher with the
   terminal's icon.

   The export writes two files:

   - `~/.local/share/applications/<desktop-id>.scratch.desktop`, the menu entry, whose command is
     `kdos-box run scratch` followed by the entry's command;
   - `~/.local/bin/<command>@scratch`, a command you can type, which runs the same thing with its
     own arguments appended.

   `kdos-box unexport scratch <desktop-id>` removes both.

Two other bases are available:

- `base=pack:<id>` makes a box on an installed pack. It needs no network, and the pack was
  verified when it was installed.
- `base=box:<name>` makes a box on another box's base, read from that box's profile and saved in
  the new one, with an empty writable layer. `kdos-box clone` copies the other box's work as well.

### Stopping idle boxes

A box started at login keeps running past Log Out until your last login session ends, unless its
profile sets `autostop`. The first command below sets that time for one box, and the second
shows what the next sweep would do without stopping anything:

```bash
kdos-box profile app.hugin autostop=30m
kdos-box gc --dry-run                  # what the next sweep would stop
```

With nothing past its time, `gc --dry-run` prints `nothing to stop`.

The user service `timers` runs `kdos-box gc` every ten minutes, from your first login to your last
logout. It stops a box only when both of these hold:

- the box has run longer than its `autostop` time, counted from when it started;
- the desktop confirms that the box has no window open.

When the desktop cannot be asked, it stops nothing.

### Removing an application

```bash
kdos app remove app.hugin
```

This removes the box, the application's image, and each runtime image above the base that no
remaining box is built on, then regenerates the launchers. The base image is never removed, and
neither is the box's profile.

When you remove the last box built on the base, including a box made from Debian packages (a
`deb:` base), the command says the base was kept, names the image it is built on and their size,
and gives the `podman rmi kdos/base debian:trixie-20261123-slim` that frees the space.

The box is removed with `kdos-box remove`, which refuses a running box. In that case the command
prints `kdos-appbox: app.hugin was not uninstalled` and touches no image. Stop the box first with
`kdos-box stop app.hugin`.

### Updating an application

An application has an update when the catalogue describes one of its images differently from
the one built on your machine. The first command shows which applications do, and the other two
update one application or all of them:

```bash
kdos app list                 # an application with an update shows the state `update`
kdos app update app.hugin
kdos app update --all
```

The update works in this order:

1. It builds again every image of the application's chain that the catalogue now describes
   differently, from the first such row up.
2. It stops the box and removes it, with its profile kept.
3. It creates the box again over the new image.

The files the application wrote stay. When a build fails the box is left on its old image. See
[Updating](updating.md#updating-boxed-applications).

### On the live medium and on an installed system

Boxes behave differently on the live medium (the USB stick or disc you boot KDOS from without
installing it) than on an installed system.

On the live medium the home directory is on the boot overlay, the writable layer the live system
puts over its read-only image, and the kernel will not stack a box's writable layer on it. The
consequences are:

- A pack box's writes go to a tmpfs (a filesystem in memory) under `/run/user/<uid>/kdos/boxes/`
  and end with the session. `kdos-appbox status` marks the box `ephemeral`, and `kdos doctor`
  lists the check as a skip.
- Podman's own store uses `fuse-overlayfs` there. On an installed system the first run switches
  your store to the kernel's overlay driver (see [Containers](containers.md)).
- Everything built on the live medium is in RAM unless the medium has a persistence store.

## Tips

- `render` chooses who draws. `auto` uses the card when a `/dev/dri/renderD*` node with 3D behind it
  opens for you, and `software` forces `LIBGL_ALWAYS_SOFTWARE=1`. Under QEMU (a virtual machine program)
  without virgl (its 3D acceleration), `auto` resolves to software.
- `touch ~/.config/kdos/a11y` turns accessibility on in every box. `KDOS_A11Y=1` does it for one
  launch.
- A store install that fails part-way keeps what it built: of six applications where the fourth
  fails, the other five are installed.
- A box shares your whole home directory by default. `home=private` gives a box one of its own, at
  `~/.local/share/kdos/boxes/<name>`.

## Troubleshooting

Start with these two commands. `kdos doctor` runs the checks listed below, and
`kdos-appbox status` prints what the pack daemon reports and then the state of every store box:

```bash
kdos doctor
kdos-appbox status
```

`kdos doctor` checks boxes in three of its sections:

- Its Boxes section checks EROFS (the read-only filesystem packs use), the pack daemon, that you
  are uid 1000, and whether your home can hold a box's writable layer.
- Its Containers and Desktop sections check `/etc/subuid`, `/etc/subgid` and the setuid bits on
  [`newuidmap`]{.idx} and [`newgidmap`]{.idx}. The two files list the extra user and group ids
  your account may use inside a container, and the two programs apply them. A setuid bit is a
  file permission that makes a program run with its owner's privileges.

The entries below are listed by the message you see, or by the symptom.

`<id>: the image built and the box did not`
: The images were built, and creating the box after them failed. Podman's own message is above
  this line, and the images stay built. `kdos app install <id>` tries the box again without
  rebuilding them, and `kdos-box remove <id>` deletes the profile the failed create left. See
  [Installing an application](#installing-an-application).

`<id>: <row> did not build`
: The lines above it are the end of the build's log, `~/.cache/kdos-appbox/build-<row>.log`, which
  holds both of podman's output streams. The reason is there. Examples are a package with no
  installation candidate, `no space left on device`, or for VSCodium
  `no release asset ends in amd64.deb`, which is GitHub refusing the release query (60 an hour
  from one address) or no network. `kdos-appbox -v install <id>` shows the build as it runs.

`<id>: not enough room`
: The images still to build need about twice what the catalogue says they add, and that is more
  than is free where podman keeps them. On a live session with no persistence store that place
  is the memory overlay, which a large application overruns: VSCodium's first install needs
  about 2.7G there and a 2 GB overlay refuses it. Install it on an installed system, on a live
  session with a persistence store
  ([`kdos persist`](../../kdos/04-programs/kdos-command.md#kdos-persist)), or on a machine with
  more memory. See
  [install and uninstall](../../kdos/04-programs/kdos-appbox.md#install-and-uninstall).

A launch does nothing
: Run it from a terminal with the engine's messages shown: `kdos-appbox -v run <app>`. The
  stage timings of recent launches are in `$XDG_RUNTIME_DIR/kdos-appbox.trace`.

`could not start <name>`
: `kdos-box enter` prints this when the box will not start, without the engine's message, and
  `kdos-box start` prints nothing at all. Look at the container with
  `podman ps -a` and `podman logs <name>`, or in the *Containers* terminal program, `podman-tui`.

No box starts, and the engine exits 125
: `newuidmap` or `newgidmap` has lost its setuid bit. `kdos doctor` names it. The fix is
  `sudo chmod 4755 /usr/bin/newuidmap /usr/bin/newgidmap`, which puts the bit back; it needs
  `sudo` because root owns both files.

`mkdir /var/lib/containers/storage: permission denied` on every box command
: The engine is using root's store: `/etc/containers/storage.conf`, or your own, names a
  `graphroot` or `runroot`. See [Containers](containers.md#troubleshooting).

A box's work is gone after a reboot
: It ran on the live medium, or `kdos-appbox status` marks it `ephemeral`; see
  [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box).

`could not create box '<name>'` on a launch
: The box does not exist and the launch could not make it. What to look at depends on the kind
  of box. A pack box is made over its packs, and the line above names the cause, such as
  `kdos-packd is not running`. A store box is made over its local image `kdos/<id>`, with
  podman's message above; when that image is gone, `kdos app install <id>` builds it and creates
  the box again.

A profile change has no effect
: Namespace and directory keys apply at creation: stop and remove the box, then launch the
  application again, which creates either kind of box over its kept profile. On a box made from
  somebody else's image, a `memory` or `cpus` value that is not a plain size or number is
  refused at creation with a warning; see
  [Changing what a box may share](#changing-what-a-box-may-share). A `grant` change reaches the
  box's next client, not a running one.

`kdos-box snapshot` says `<name> has nothing written to snapshot`
: There are two causes. The box was built from a container image, and its writes are in the
  engine's store. Or it is a pack box on the live medium, whose writes are on a temporary
  filesystem under `/run/user/<uid>/kdos/boxes/`.

## Known gaps

- [A box can be granted only the nine named groups of Wayland globals](../../kdos/06-reference/known-gaps.md#a-box-can-be-granted-only-the-nine-named-groups-of-wayland-globals)
- [A boxed application is given your location without being asked](../../kdos/06-reference/known-gaps.md#a-boxed-application-is-given-your-location-without-being-asked)
- [A catalogue change reaches an installed application only when it is updated](../../kdos/06-reference/known-gaps.md#a-catalogue-change-reaches-an-installed-application-only-when-it-is-updated)
- [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)
- [A box is not a security boundary against you](../../kdos/06-reference/known-gaps.md#a-box-is-not-a-security-boundary-against-you)
- [A running GTK 4 or libadwaita program takes a new accent only at its next start](../../kdos/06-reference/known-gaps.md#a-running-gtk-4-or-libadwaita-program-takes-a-new-accent-only-at-its-next-start)

## See also

- [Applications](../../kdos/02-user-guide/applications.md): the user guide's chapter, the store and the everyday commands
- [kdos-appbox](../../kdos/04-programs/kdos-appbox.md): every command, the launch path and the profile keys
- [Packs and boxes](../../kdos/03-architecture/packs-and-boxes.md): the two lanes, composition and the box
- [Containers](../../kdos/03-architecture/security-model.md#containers) in the security model: what a box shares and what that means
- [kdos app](../../kdos/04-programs/kdos-command.md#kdos-app)
- [Packs](packs.md), [Containers](containers.md), [Updating](updating.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 438.* Previous: [437. Packs](packs.md) · [Contents](../README.md) · Next: [439. Containers](containers.md)
