# Containers

This page is for anyone who wants to run containers on KDOS directly: to try another
distribution, build an image, or use a tool that expects Docker.

A container is a group of processes that the kernel gives its own view of the filesystem, so the
programs in it see their own system files instead of the host's. A container starts from an
*image*, a packaged set of files, which usually comes from a *registry*, a server that stores
images.

KDOS ships a [container engine]{.idx}, Podman. The engine is the program that creates, starts and
removes containers. Podman here is [rootless]{.idx term="rootless containers"}: your own account
runs the containers, and no daemon (a program that stays running in the background) runs as root
on their behalf.

Several tools come with it:

- distrobox, for interactive [containers]{.idx term="container"} that share your home;
- buildah and skopeo, for building and copying images;
- two terminal programs that show what is running.

The [boxes]{.idx term="box"} that the catalogue's applications run in are Podman containers too.
They are managed by [`kdos-box`]{.idx} ([Boxes](boxes.md)). This page is about using the engine
directly.

The page covers:

- running a container;
- the subordinate ids and [cgroups]{.idx term="cgroup"} (the kernel's control groups, which apply
  resource limits) a rootless container needs;
- the storage driver;
- building images;
- the Docker API socket that some tools want;
- what to check when a container will not start.

## Installation

The engine and its tools are ports on the `containers` shelf. A
[port](../17-appendices/glossary.md#port) is one piece of software as the tree describes it, and a
[shelf](../17-appendices/glossary.md#shelf) is the subject directory a port is filed under.

| Port | What it installs |
|---|---|
| [podman](#port-podman) | [`podman`]{.idx}, `podman-remote`, a `docker` command that runs `podman`, the helpers in [`/usr/lib/podman`]{.idx}, and [`kdos-podman-api`]{.idx} |
| [containers-common](#port-containers-common) | Everything under [`/etc/containers`]{.idx}, which podman, buildah and skopeo all read |
| [crun](#port-crun) | The OCI runtime that starts a container's processes |
| [conmon](#port-conmon) | The monitor process each running container has |
| [netavark](#port-netavark), [aardvark-dns](#port-aardvark-dns) | Container networks and their name server |
| [passt](#port-passt) | `pasta`, the user-mode network of a rootless container |
| [slirp4netns](#port-slirp4netns) | The other user-mode network, for a container started with `--network slirp4netns` |
| [fuse-overlayfs](#port-fuse-overlayfs) | The [overlay]{.idx} driver in user space, used on the live medium |
| [catatonit](#port-catatonit) | The small init behind `--init` and a pod's infra container |
| [distrobox](#port-distrobox) | `distrobox`: containers that share your home and look like part of the host |
| [buildah](#port-buildah), [skopeo](#port-skopeo) | Building images, and inspecting and copying them between registries |
| [podman-tui](#port-podman-tui), [lazydocker](#port-lazydocker) | The two *Containers* entries in the menu |

Three more pieces come from outside the shelf:

- [`newuidmap`]{.idx} and [`newgidmap`]{.idx}, the setuid helpers that map a range of ids into a
  rootless container, come from [shadow](#port-shadow). A setuid program runs with the rights of
  the file's owner instead of the rights of the user who starts it.
- The base filesystem supplies [`/etc/subuid`]{.idx} and [`/etc/subgid`]{.idx}, the files that
  list those id ranges.
- [elogind](#port-elogind), the service that keeps track of who is logged in, delegates a cgroup
  subtree to every login's session. Rootless Podman applies resource limits through that subtree.

Every port in the table is on the installation image except podman-tui and lazydocker. To add one
of those two, run `sudo kdos update install <port>` (see
[Installing software](updating.md#installing-software)).

Podman has no daemon, so there is no container service to enable. The API socket that Docker
clients use is started on demand by `kdos-podman-api`, described below.

## Configuration

This section goes through the files that decide how the engine behaves: the system-wide settings,
the id ranges, the cgroup that carries resource limits, your own storage setting, and the script
that starts the API service.

### /etc/containers

The files under `/etc/containers` are the system-wide settings that podman, buildah and skopeo
read. All four files are written by the [containers-common](#port-containers-common) port's
`build.sh`:

<!-- kfs:include ports/core/containers/containers-common/build.sh lines=14-51 pin=15f5884f2859 -->

What the four files set:

- The cgroup manager is `cgroupfs`, because the other one Podman offers, `systemd`, needs systemd.
- `storage.conf` names the driver and its mount program but no store path. The *storage driver*
  is the method the engine uses to stack an image's read-only layers under a container's writable
  one, and the *store* is the directory where the engine keeps images and containers. With no path
  given, root's store is the engine's default, `/var/lib/containers/storage`, and yours is under
  your home.

  The missing path matters. Rootless Podman reads a `graphroot` or `runroot`, the two settings
  that name a store's directories, from this file as well: with root's paths in it, every
  container an ordinary account starts fails with
  `mkdir /var/lib/containers/storage: permission denied`.
- `policy.json` accepts any image and checks no signature.
- A short image name such as `alpine` is looked up on `docker.io` alone.

What each setting means is in
[Containers](../../kdos/06-reference/configuration.md#containers).

### /etc/subuid and /etc/subgid

These two files give each account the spare user and group ids that a rootless container needs.

Inside a rootless container there are many user ids (root, daemons, users), but outside it they
all belong to you. Each account therefore needs a range of *subordinate ids* that the container's
ids are mapped onto. The base filesystem ships `/etc/subuid` and `/etc/subgid` with the same
content:

<!-- kfs:include fs/etc/subuid -->

Each line holds an account name, the first id of its range, and how many ids the range has.

The installer renames the `kdos` entries to the account you create. `useradd` gives a new account a
range of its own, as `SUB_UID_MIN`, `SUB_UID_COUNT` and their `SUB_GID_` counterparts in
`/etc/login.defs` say.

### The delegated cgroup

This section matters when you want to cap a container's memory, processor time or number of
processes.

Rootless Podman applies `--memory`, `--cpus` and `--pids-limit` through a cgroup subtree it owns.
elogind gives every session one, from `fs/etc/elogind/logind.conf.d/50-kdos.conf`:

<!-- kfs:include fs/etc/elogind/logind.conf.d/50-kdos.conf lines=30-35 pin=82a2bc074466 -->

The controllers are enabled at the root by `/etc/init.d/15_cgroups.sh` at boot. Every login through
PAM, the framework that programs use to check who you are, is an elogind session with such a
subtree. That holds for the desktop's login, a console's and the greeter's alike.

A limit takes effect in a session the user owns, which is the graphical session and the session
of the user's services. There the user owns `/sys/fs/cgroup/<session>` and its `cgroup.procs`,
and `crun` makes the container a cgroup beside the session's own, with the limit in it. A session
of root's, such as `su -` from root's console, is root's, and a container with a limit does not
start there ([Boxes are measured by their processes, and their limits hold only in a login the
user owns](../../kdos/06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)).

An SSH login opens no PAM session and stays outside every session's cgroup, where no limit can
apply.

### ~/.config/containers/storage.conf

This file chooses the storage driver for your own containers.

Your own store is `~/.local/share/containers/storage`, and its run directory is
`$XDG_RUNTIME_DIR/containers`. To print the store's path, run
`podman info --format '{{.Store.GraphRoot}}'`.

[`/etc/containers/storage.conf`]{.idx} mounts the store through [`fuse-overlayfs`]{.idx}, an
[overlay](../../kdos/06-reference/glossary.md#overlay) filesystem that runs as an ordinary
program instead of inside the kernel. The live medium needs that, because its home directory is on
the boot overlay and the kernel will not stack an overlay's writable layer on another overlay.

On an installed system, `kdos-appbox` writes `~/.config/containers/storage.conf` naming the
kernel's own, faster overlay driver. It checks each time it runs, and writes the file only when
all three hold:

- the file does not exist yet;
- the store holds no container;
- your home is on ext2, ext3, ext4, btrfs, XFS or F2FS.

The two drivers record deleted files differently, so once a container exists the driver must not
change. See
[Storage drivers](../../kdos/04-programs/kdos-appbox.md#storage-drivers).

### kdos-podman-api

Some programs expect a Docker-style API socket: a file they connect to, with a service answering
on the other side. Socket activation is systemd's way of starting such a service when the first
client connects. Without systemd there is no socket activation to start one on demand, so the
[podman](#port-podman) port installs a small script, `kdos-podman-api`.

The script does two things:

1. It starts `podman system service` when nothing answers on your socket,
   `$XDG_RUNTIME_DIR/podman/podman.sock` (`/run/podman/podman.sock` for root).
2. It then runs the command you give it against that socket.

The service exits after five minutes with no client:

<!-- kfs:include ports/core/containers/podman/build.sh lines=39-97 pin=2f2d1e86bdb2 -->

The *Containers* menu entry runs [`podman-tui`]{.idx} through it:

<!-- kfs:include ports/core/containers/podman-tui/build.sh lines=20-31 pin=e3f88e31e447 -->

## Usage

The commands in this section run as your own account. None of them needs `sudo`.

### Running a container

1. Run one, removed again when it exits. This command starts a shell (`sh`) in a container made
   from the `alpine` image; `--rm` removes the container on exit and `-it` connects it to your
   terminal:

   ```bash
   podman run --rm -it docker.io/library/alpine:latest sh
   ```

2. List what exists, running or not, and the images:

   ```bash
   podman ps -a
   podman images
   ```

3. Stop and remove a container, and remove an image:

   ```bash
   podman stop <name>
   podman rm <name>
   podman rmi <image>
   ```

`podman ps -a` also lists the boxes. Manage those with `kdos-box`, because it keeps their profiles
and composed roots in step. Removing a box with `podman rm` leaves its profile and its pack mounts
behind.

A box's image is kept when the box is removed, so the box can be made again offline. An image is
released in one of these ways:

- `kdos-box remove <name> --purge` runs `podman rmi` on the box's image when no other box names it.
- `podman rmi <image>` releases one left behind.
- The `kdos/…` images belong to `kdos app`, whose `remove` releases them.

### A distrobox

distrobox makes a container that shares your home directory, your user and the host's display, so
programs in it feel installed. The first command below creates a container named `dev` from a
Debian image, and the second opens a shell in it:

```bash
distrobox create --name dev --image docker.io/library/debian:stable
distrobox enter dev
```

The first `enter` sets the container up and prints `Container Setup Complete!`. Inside, `$HOME` is
`/home/<you>` and `id -un` is your own name. `distrobox enter dev -- <command>` runs one command
and returns.

`distrobox rm -f dev` removes the container. It can wait ten seconds on a container that ignores
podman's stop signal and then report that it could not be stopped. When that happens, run it
again.

The boxes `kdos-box create <name> base=image:<ref>` makes are distrobox containers, with a profile
and the desktop's launchers; see [Boxes](boxes.md#a-box-of-your-own).

### Building and copying images

A `Containerfile` is a text file of instructions for building an image. The four commands below
do the following, in order:

1. `podman build` builds an image named `localhost/mytool` from the `Containerfile` in the current
   directory.
2. `buildah bud` builds the same image with buildah.
3. `skopeo inspect` prints the details of an image in a registry.
4. `skopeo copy` copies an image from a registry into the file `alpine.tar`.

```bash
podman build -t localhost/mytool -f Containerfile .
buildah bud -t localhost/mytool -f Containerfile .
skopeo inspect docker://docker.io/library/alpine:latest
skopeo copy docker://docker.io/library/alpine:latest oci-archive:alpine.tar
```

### Programs that speak the Docker API

`podman-tui`, [`lazydocker`]{.idx} and other Docker clients talk to a service over a socket. Run
them through `kdos-podman-api`, which starts the service when it is not running and sets
`DOCKER_HOST`, the variable that tells a Docker client where the socket is:

```bash
kdos-podman-api lazydocker
kdos-podman-api podman-tui
```

The menu's *Containers* and *Containers (lazydocker)* entries do this.

A login shell already has `DOCKER_HOST` naming the same socket, set by
`/etc/profile.d/podman-docker.sh` from the podman port. Nothing listens on it, though, unless
`kdos-podman-api` has started the service and the service has not yet exited. A Docker client run
on its own therefore usually finds no socket.

`kdos-podman-api` gives `podman-tui` its connection through a file. It writes a small
containers configuration that names the socket, `$XDG_RUNTIME_DIR/podman/kdos-api.conf`, and
points `CONTAINERS_CONF_OVERRIDE` at it. When you have exported a `CONTAINERS_CONF_OVERRIDE` of
your own, it leaves yours in place and sets only `DOCKER_HOST`.

Any command works in place of a client, which is the quickest check that the service starts:

```bash
kdos-podman-api sh -c 'podman-remote --url "$DOCKER_HOST" version'
```

### Limiting a container

The first command below starts a container with a 2 GB memory limit and two processors. The
second, typed inside it, shows which cgroup the container is in:

```bash
podman run --rm -it --memory 2g --cpus 2 docker.io/library/alpine:latest sh
cat /proc/self/cgroup
```

Podman accepts the limit, but whether the kernel applies it depends on the container landing in
your session's delegated cgroup, which [The delegated cgroup](#the-delegated-cgroup) says not to
rely on. Check instead of assuming:

- `cat /proc/self/cgroup` in the container names its cgroup.
- `cat /sys/fs/cgroup/memory.max` there prints `2147483648` only when the 2 GB limit is in force.
- A shell on the host that prints `0::/` is in no session, and a `--memory` container started from
  it has no `memory.max` file at all.

### On the live medium and on an installed system

Where the store lives, and which driver it uses, depends on how KDOS was started:

- On the live medium the store is on the overlay in RAM, goes through `fuse-overlayfs`, and is gone
  at power-off unless the medium has a persistence store ([Live persistence](live-persistence.md)).
- On an installed system the store is on disk, and uses the kernel's overlay driver once
  `kdos-appbox` has written your `storage.conf`.

## Tips

- `docker` is a script that runs `podman` with the same arguments. It prints
  `Emulate Docker CLI using podman. Create /etc/containers/nodocker to quiet msg.` on each run
  until [`/etc/containers/nodocker`]{.idx} or `~/.config/containers/nodocker` exists.
- `podman run --init` and pods use `catatonit`, at `/usr/lib/podman/catatonit`. Inside the
  container it is process 1, named `/run/podman-init`.
- Quadlet, `podmansh`, `podman auto-update` and `podman generate systemd` are not installed,
  because there is no systemd to read or run the units they need. Their manual pages are not
  installed either.
- An image pulled by a short name comes from `docker.io`. For any other registry, give the full
  reference (`quay.io/...`, `ghcr.io/...`).
- `podman system df` shows how much space images, containers and volumes take, and
  `podman system prune` removes what nothing uses. It removes stopped boxes too, so run it with
  care on a desktop with applications installed.

## Troubleshooting

Start with `kdos doctor` ([Diagnostics](diagnostics.md)), run as your own account. Two of its
sections look at containers:

- Its Containers section checks that the mount namespace's root is `/`, that `/etc/subuid` and
  `/etc/subgid` carry your range, and that `podman info` can open your store.
- Its Desktop section checks the setuid bits on `newuidmap` and `newgidmap`.

On a healthy machine:

```text
Containers
  [ ok ] mount namespace root is /
  [ ok ] subuid mapping present
  [ ok ] subgid mapping present
  [ ok ] podman store /home/<you>/.local/share/containers/storage
```

When `podman info` fails, the line is a `[warn]` that carries podman's own first line of error.

The rest of this section lists each symptom, followed by its cause and what to do.

`Error: creating runtime static files directory "/var/lib/containers/storage/libpod": mkdir /var/lib/containers/storage: permission denied`
: Rootless Podman is using root's store, because a `storage.conf` it reads names `graphroot` or
  `runroot`. `podman info --format '{{.Store.GraphRoot}}'` should print a path under your home.
  `/etc/containers/storage.conf` as shipped names neither; remove the two lines from it, or from
  `~/.config/containers/storage.conf`. `kdos doctor` shows the same error on its
  `podman info fails` line.

Every container fails, the engine exits 125
: `newuidmap` or `newgidmap` has lost its setuid bit. Put it back with
  `sudo chmod 4755 /usr/bin/newuidmap /usr/bin/newgidmap`. The command needs `sudo` because root
  owns both files.

`no subuid ranges found for user`
: Your account has no line in `/etc/subuid` or `/etc/subgid`. Read both files, pick a range that
  overlaps no other account's (the example assumes nothing uses 300000 to 365535), add it, then run
  `podman system migrate`:

  ```bash
  sudo usermod --add-subuids 300000-365535 --add-subgids 300000-365535 "$USER"
  podman system migrate
  ```

A container fails to mount its root on the live medium
: A `~/.config/containers/storage.conf` names the kernel's overlay driver, which cannot stack on
  the boot overlay. Move the file aside, and the system file's `fuse-overlayfs` setting applies.
  Containers made under the other driver cannot be used with this one.

A container with a `--memory` or `--cpus` limit does not start
: `crun: cannot set limits without cgroups` means the shell is in a session of root's, or in none,
  where no limit can apply; see [The delegated cgroup](#the-delegated-cgroup). Start it from a
  terminal of the graphical session, where `cat /proc/self/cgroup` prints `0::/<session>/session`.

`podman-tui` or `lazydocker` shows nothing
: Run it through `kdos-podman-api`, which starts the API service. When that fails it says
  `nothing answers on <socket>`. To see why, run `podman system service --time=0` in a terminal.

An image pull refuses to start
: [`/etc/containers/policy.json`]{.idx} is missing. Reinstall
  [containers-common](#port-containers-common) with `sudo kpkg install -f containers-common` (see
  [kpkg](kpkg.md)).

## Known gaps

- [The *Containers* menu entries have not been opened on a built image](../../kdos/06-reference/known-gaps.md#the-containers-menu-entries-have-not-been-opened-on-a-built-image)
- [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)
- [Boxes are measured by their processes, and their limits hold only in a login the user owns](../../kdos/06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)
- [A box is not a security boundary against you](../../kdos/06-reference/known-gaps.md#a-box-is-not-a-security-boundary-against-you)
- [Some command-line programs build after Qt](../../kdos/06-reference/known-gaps.md#some-command-line-programs-build-after-qt): podman and distrobox build in `43_toolkits`, so a build that stops before it has neither.

## See also

- [Containers](../../kdos/03-architecture/security-model.md#containers) in the security model: rootless containers, profiles, and what a pulled image is trusted for
- [Containers](../../kdos/06-reference/configuration.md#containers) in the configuration reference
- [Storage drivers](../../kdos/04-programs/kdos-appbox.md#storage-drivers): the driver choice and why it must not change
- [Principles: no systemd](../../kdos/01-philosophy/principles.md#no-systemd): what replaces systemd's user slice
- [Boxes](boxes.md), [Packs](packs.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 437.* Previous: [436. Boxes](boxes.md) · [Contents](../README.md) · Next: [438. Virtual machines](virtual-machines.md)
