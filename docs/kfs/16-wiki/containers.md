# Containers

KDOS has [Podman]{.idx term="podman"}, a [container engine]{.idx}. Your own account runs the containers,
with no root daemon. This page is about using it directly. The containers that KDOS's boxed
applications run in are managed with `kdos-box`; see [Boxes](boxes.md).

## Installation

These are on the image:

| Part | Port |
|---|---|
| [`podman`]{.idx}, a `docker` command that runs it, and [`kdos-podman-api`]{.idx} | [podman](#port-podman) |
| The settings in `/etc/containers` | [containers-common](#port-containers-common) |
| `distrobox`: containers that share your home | [distrobox](#port-distrobox) |
| `buildah` and `skopeo`: building and copying images | [buildah](#port-buildah), [skopeo](#port-skopeo) |

These are not, and you can add them:

```bash
sudo kdos update install podman-tui        # containers in a terminal window
sudo kdos update install lazydocker        # the same, another program
sudo kdos update install podman-compose    # runs Compose files
```

There is no service to start.

## Configuration

### /etc/containers

| File | Sets |
|---|---|
| `containers.conf` | How containers are run and reach the network |
| `storage.conf` | How images are stacked on the disk |
| `registries.conf` | A short image name such as `alpine` is looked up at `docker.io` |
| [`policy.json`]{.idx term="/etc/containers/policy.json"} | **Any image is accepted, and no signature is checked** |

**Do not set `graphroot` or `runroot` in `storage.conf`.** Your own containers would then try to use
root's store, and fail. See [Containers](../../kdos/06-reference/configuration.md#containers).

### /etc/subuid and /etc/subgid

These files give each account the spare user and group ids its containers need:

```text
kdos:100000:65536
root:200000:65536
```

The installer and `useradd` write a line for every account they make.

### ~/.config/containers/storage.conf

Your images and containers are in `~/.local/share/containers/storage`, and root's in
`/var/lib/containers`. Both [A/B slots](ab-slots-and-rollback.md#what-both-slots-share) use the same
ones.

On an installed system, KDOS writes this file the first time you use a box, and selects the kernel's own
overlay, which is faster. **Do not change the storage driver while you have containers**: one driver
cannot read what the other wrote. See
[Storage drivers](../../kdos/04-programs/kdos-appbox.md#storage-drivers).

## Usage

None of these commands needs `sudo`.

### Running a container

```bash
podman run --rm -it docker.io/library/alpine:latest sh   # a shell, removed when you leave
podman ps -a                                             # every container
podman images
podman stop <name>
podman rm <name>
podman rmi <image>
```

`podman ps -a` lists your boxes too. **Do not stop or remove those with `podman`**: `kdos-box` keeps
their settings and mounts in step.

### A distrobox

A distrobox shares your home directory, your account and the screen with the system:

```bash
distrobox create --name dev --image docker.io/library/debian:stable
distrobox enter dev
distrobox enter dev -- <command>
distrobox rm -f dev
```

If `rm` says that the container could not be stopped, run it again.
[`kdos-box create`](boxes.md#a-box-of-your-own) makes the same kind of container, with settings, a name in
System Settings and its programs in the menu.

### Building and copying images

```bash
podman build -t localhost/mytool -f Containerfile .
skopeo inspect docker://docker.io/library/alpine:latest
skopeo copy docker://docker.io/library/alpine:latest oci-archive:alpine.tar
```

`buildah bud` takes the same options as `podman build`.

### Programs that speak the Docker API

Some programs want Docker's socket. Nothing serves one until you ask, so start them like this:

```bash
kdos-podman-api lazydocker
kdos-podman-api sh -c 'podman-remote --url "$DOCKER_HOST" version'   # a quick test
```

It starts Podman's service on `$XDG_RUNTIME_DIR/podman/podman.sock` and sets `DOCKER_HOST`. The service
ends after five minutes with no client. The *Containers* entries in the menu do the same.

With `podman-compose` installed, `podman compose` runs Compose files.

### Limiting a container

```bash
podman run --rm -it --memory 2g --cpus 2 docker.io/library/alpine:latest sh
```

Run it from a terminal of the desktop session. An SSH login, or a shell of root's, does not own a
[cgroup]{.idx}, and no limit can hold there. To check, run `cat /sys/fs/cgroup/memory.max` in the
container: it prints `2147483648`.

### On the live medium

Images and containers are in memory there, and gone at the restart unless the medium has a
[persistence store](live-persistence.md).

## Tips

- To stop the notice that `docker` prints on each run, create
  [`/etc/containers/nodocker`]{.idx} or `~/.config/containers/nodocker`.
- For a registry other than `docker.io`, give the full name: `quay.io/…`, `ghcr.io/…`.
- `podman system df` shows the space used. **`podman system prune` also deletes stopped boxes.**
  `podman image prune` removes only layers nothing uses.
- Quadlet, `podman auto-update` and `podman generate systemd` are left out, because they need systemd.
  To run a container as a service, see [Writing a service](writing-a-service.md).

## Troubleshooting

Start with `kdos doctor`. Its Containers section checks your id ranges and your store.

`mkdir /var/lib/containers/storage: permission denied`
: A `storage.conf` names `graphroot` or `runroot`. Delete those lines from
  `/etc/containers/storage.conf` or `~/.config/containers/storage.conf`.

Every container fails, and the engine exits 125
: [`newuidmap`]{.idx} or [`newgidmap`]{.idx} has lost its setuid bit:

  ```bash
  sudo chmod 4755 /usr/bin/newuidmap /usr/bin/newgidmap
  ```

`no subuid ranges found for user`
: Your account has no line in `/etc/subuid` or `/etc/subgid`. Pick a range no other account has:

  ```bash
  sudo usermod --add-subuids 300000-365535 --add-subgids 300000-365535 "$USER"
  podman system migrate
  ```

A container cannot mount its root on the live medium
: Your own `storage.conf` selects the kernel's overlay, which does not work there. Move the file away.

`crun: cannot set limits without cgroups`
: You started a container with a limit outside the desktop session; see
  [Limiting a container](#limiting-a-container).

`nothing answers on <socket>`
: Podman's service did not start. Run `podman system service --time=0` in a terminal to see why.

An image pull refuses to start
: `/etc/containers/policy.json` is missing. Install its package again:
  `sudo env KPKG_FETCH=1 kpkg install -f containers-common`.

## Known gaps

- [The *Containers* menu entries have not been opened on a built image](../../kdos/06-reference/known-gaps.md#the-containers-menu-entries-have-not-been-opened-on-a-built-image)
- [Boxes are measured by their processes, and their limits hold only in a login the user owns](../../kdos/06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)

## See also

- [Containers](../../kdos/03-architecture/security-model.md#containers) in the security model
- [Containers](../../kdos/06-reference/configuration.md#containers) in the configuration reference
- [Boxes](boxes.md), [Packs](packs.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 441.* Previous: [440. Boxes](boxes.md) · [Contents](../README.md) · Next: [442. Virtual machines](virtual-machines.md)
