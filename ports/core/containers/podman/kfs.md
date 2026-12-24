## About

Podman is a container engine: it runs programs in containers, isolated environments with their
own filesystem. It needs no daemon (a background service) and runs as an ordinary user.

In KDOS it is what a [box]{.idx} is. Every catalogue application runs in a rootless Podman
container of its own, rootless meaning that no root rights are involved.
[kdos-appbox](#port-kdos-appbox) drives Podman for this:

- it creates the container, with `podman create` over the application's image for a store box
  and `podman create --rootfs` for a pack;
- it starts the container with `podman start` and enters it with `podman exec`.

The catalogue's images are built with `podman build` on the machine that installs them. A
development box over somebody else's image is made with `distrobox create` instead.
[distrobox](#port-distrobox), [podman-tui](#port-podman-tui) and
[lazydocker](#port-lazydocker) sit on top of Podman. The launch path is in
[kdos-appbox](../../../../docs/kdos/04-programs/kdos-appbox.md#the-launch-path).

The port differs from a plain upstream build in three ways, the last two because KDOS has no
systemd:

- it builds upstream's Go makefile with a set of build tags of its own;
- it installs the makefile's targets one by one instead of upstream's `install`, which would add
  systemd units, and removes what only systemd reads;
- it carries a patch that lets a build tag leave the systemd-only commands out of the binary.

Its configuration in `/etc/containers` belongs to [containers-common](#port-containers-common),
not to this package, because buildah and skopeo read it too. The settings are in
[Containers](../../../../docs/kdos/06-reference/configuration.md#containers).

## Flags

- `BUILDTAGS` — The list of build tags the makefile compiles `podman` with. A build tag is a word
  that switches an optional part of a Go program in or out at compile time. The recipe passes the
  list on the `make` command line, so it replaces upstream's whole list. That list is
  `grpcnotrace`, `seccomp` on Linux, and whatever the `hack/*_tag.sh` scripts print after probing
  the build machine: `apparmor`, `systemd`, `libsubid`, `libsqlite3` and the btrfs exclusion.
  Only the four tags below are set, whatever the build root holds. In particular there is no
  `systemd` tag, as KDOS has no systemd, and no `apparmor` or `libsubid`.
- `seccomp` — Compiles in seccomp filtering through [libseccomp](#port-libseccomp), so each
  container runs under the syscall filter its profile names. Such a filter is a list of the
  kernel requests the container may make.
- `libsqlite3` — Links the database Podman keeps its state in against the
  [sqlite](#port-sqlite) port, instead of compiling the copy of SQLite bundled with the Go
  binding.
- `exclude_graphdriver_btrfs` — Leaves out the btrfs storage driver. The store uses the overlay
  driver through [fuse-overlayfs](#port-fuse-overlayfs) (see `storage.conf`), and the btrfs driver
  would compile against [btrfs-progs](#port-btrfs-progs)' headers whenever they happened to be
  installed.
- `exclude_systemd_commands` — Leaves `podman generate systemd`, `podman quadlet` and
  `podman auto-update` out of the binary. The first two write or manage systemd units, which
  nothing on KDOS reads, and the third restarts containers through the systemd units that run
  them. The tag also makes `podman generate --help` name Kubernetes YAML alone as what the
  command produces. The tag is not upstream's: it comes from the patch below, and without the
  patch it would be accepted and do nothing.
- `REMOTETAGS` — The tag list `podman-remote` is built with, which `BUILDTAGS` does not reach.
  It is upstream's default (`remote`, `containers_image_openpgp`, the btrfs exclusion) with
  `exclude_systemd_commands` added, so `podman-remote` leaves out the same three commands.
- `GOFLAGS="$GOFLAGS \"-ldflags=-s -w\""` — Extends the tree's exported `GOFLAGS` with `-s -w`,
  two linker flags that drop the symbol table and DWARF, the debugging data. It applies to any
  binary the makefile builds without an `-ldflags` of its own. See
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go).
- `EXTRA_LDFLAGS="-s -w"` — The same two flags for the binaries the makefile does link with its
  own `-ldflags`, which a `GOFLAGS` `-ldflags` cannot reach. Upstream appends `EXTRA_LDFLAGS` to
  that string.
- `LIBEXECPODMAN=/usr/lib/podman` — Installs the helpers, `rootlessport` among them, in
  `/usr/lib/podman`. That is one of the directories Podman searches for its helper programs, and
  the one [catatonit](#port-catatonit) installs into. With `PREFIX=/usr` upstream's default would
  be `/usr/libexec/podman`.
- `GOMD2MAN=/usr/bin/go-md2man` — Converts the Markdown manual pages with the
  [go-md2man](#port-go-md2man) port. Upstream's default is a copy it builds itself from
  `test/tools`, a separate Go module.
- `install.remote` — Installs `podman-remote`, the client that drives a Podman service over its
  API socket.
- `install.docker` — Installs `/usr/bin/docker`, a shim that runs `podman`, for anything that
  calls the `docker` command. It also installs `/etc/profile.d/podman-docker.sh`. When
  `DOCKER_HOST` is unset, that file points it at the user's API socket under `$XDG_RUNTIME_DIR`,
  or at `/run/podman/podman.sock` for root.

## Patches

`0001-exclude-systemd-commands-build-tag.patch` adds the `exclude_systemd_commands` build tag.
Upstream 6.2.1 has no tag or flag that leaves out any of the three systemd commands.

The patch puts a `//go:build !exclude_systemd_commands` constraint on
`cmd/podman/generate/systemd.go` and on `cmd/podman/auto-update.go`. Such a constraint is a line
at the top of a Go file that says under which tags the file is compiled. `podman auto-update`
restarts each container through the systemd unit its `PODMAN_SYSTEMD_UNIT` label names, so on
KDOS it can only fail, and nothing else in package `main` refers to the file's symbols. The
import that registers `podman quadlet` moves from `cmd/podman/main.go` into a new
`cmd/podman/main_quadlet.go` under the same constraint.

The description of `podman generate` takes its examples from a constant defined twice in package
`generate`. The file `generate_examples_systemd.go`, under `!exclude_systemd_commands`, names
"Kubernetes YAML or systemd units". The file `generate_examples.go`, under
`exclude_systemd_commands`, names "Kubernetes YAML".

The tag is opt-in, so a build without it is upstream's binary unchanged. The patch's
documentation hunks are not behind the tag and change the manual pages in every build. From
`podman-generate(1)`'s command table they drop the `systemd` row. From `podman(1)` they drop the
`podman-auto-update` and `podman-quadlet` rows, the Quadlet paragraph and the two Quadlet entries
under SEE ALSO. The installed pages therefore do not list commands the binary lacks.

The code hunks are to be offered upstream; the documentation hunks are KDOS's own and are not
part of that offer.

## Notes

The install targets write files for systemd whatever the directory variables say. Nothing in KDOS
reads them, so the recipe deletes them afterwards:

- `install.bin` links `quadlet` into `lib/systemd/system-generators` and `user-generators` and
  adds a `tmpfiles.d` entry; `install.docker` adds tmpfiles entries and a csh profile. The recipe
  deletes `usr/lib/systemd`, `usr/lib/tmpfiles.d`, `usr/share/user-tmpfiles.d` and
  `podman-docker.csh` (no csh is installed).
- The `quadlet` helper in `/usr/lib/podman` is a systemd generator, a program systemd runs to
  produce unit files. Nothing on KDOS runs it, and with `podman quadlet` not built nothing else
  calls it, so the recipe deletes it. Quadlet `.container` files therefore do nothing on KDOS.
- `/usr/bin/podmansh`, the link to `podman` that `install.bin` makes, is deleted with
  `podmansh.1`. As a login shell it only enters a `podmansh` container, which a Quadlet under
  systemd creates, so on KDOS it has nothing to enter.
- The manual pages that document Quadlet and systemd units are deleted, so that `apropos systemd`
  and `apropos quadlet` do not send a reader to them: `podman-systemd.unit.5`, `quadlet.5`, the
  seven `podman-{build,container,image,kube,network,pod,volume}.unit.5`, `podman-quadlet.1` with
  its `-install`, `-list`, `-print` and `-rm` pages, `podman-generate-systemd.1`,
  `podman-auto-update.1`, which documents a command that needs systemd units, and the guide
  `podman-quadlet-basic-usage.7`.

Some pages that mention Quadlet stay: `podman-rootless.7`, `podman-troubleshooting.7` with its
section *Cannot enable a quadlet unit* as upstream wrote it, and the passing mentions in
`podman-pod-create.1` and `podman-system-migrate.1`. Pages other than `podman.1` that
stay, `podman-run.1` and `podman-create.1` among them, still name the deleted pages under SEE
ALSO, and `man` reports those as missing.

Under systemd, Podman's API service can be started on demand when a client connects to its
socket, which is called socket activation. There is no socket activation without systemd, so the
recipe also writes `kdos-podman-api`, a small script installed to `/usr/bin`. The *Containers*
menu entries, `podman-tui` and `lazydocker`, run their tool through it. The script does three
things:

- it starts `podman system service` with a five-minute idle timeout when nothing answers on this
  user's socket (`/run/podman/podman.sock` for root);
- it exports `DOCKER_HOST`;
- it gives `podman-tui` a default connection through `CONTAINERS_CONF_OVERRIDE` unless the caller
  set one.

The service is started under a lock, so that two launches at once do not start two services. The
lock is taken on a file descriptor that is closed for the service itself. The service inherits
every open descriptor, and one that held the lock would block every later launch until it exited.

Under the `cgroupfs` manager, rootless Podman names a container's cgroup only when the container
is created with `--cgroup-parent`. A cgroup is the kernel's group for limiting and counting a set
of processes. Without the flag crun makes one beside its caller's cgroup, which it can only from
inside a login session the user owns. A `--memory` or `--cpus` limit needs such a cgroup, in a
part of the cgroup tree the user is allowed to manage, and a container that sets one does not start
without it. How KDOS provides one is in [Principles](../../../../docs/kdos/01-philosophy/principles.md#no-systemd).
