## About

crun is an [OCI runtime]{.idx}: the program that takes a container's configuration and root
filesystem and starts its processes. It starts them in new namespaces and cgroups, the kernel
features that give a group of processes their own view of the system and their own resource
accounting. It also applies the capabilities, seccomp filter and mounts the configuration asks
for.

[podman](#port-podman) and [buildah](#port-buildah) depend on it. The shipped
`/etc/containers/containers.conf` names it as the runtime, with `cgroupfs` as the cgroup manager
because there is no systemd to delegate one (see
[Containers](../../../../docs/kdos/06-reference/configuration.md#containers)).
A KDOS box is a rootless Podman container, one that an ordinary user runs without root (see
[kdos-appbox](../../../../docs/kdos/04-programs/kdos-appbox.md)), so
every boxed application starts through crun.

The package is the `crun` program and its manual page, with `libcrun.a`, the static library the
program is linked from. No shared `libcrun` is built.

## Flags

- `./autogen.sh` — Regenerates the build system with `autoreconf -fi` before configure runs. The
  release tarball ships a `configure` of its own; the recipe replaces it. The script also runs
  `git submodule update`, which finds no repository in an unpacked tarball and fails. The failure
  is ignored, and nothing is lost: the vendored `libocispec` is already in the tarball.
- `--disable-systemd` — Builds no systemd support. crun cannot then create the cgroup through
  systemd's D-Bus API, and it needs no libsystemd. Support is on unless this flag is given, and
  configure stops with `Missing libsystemd headers` when the headers are absent, as they are on
  KDOS. Containers use the `cgroupfs` manager instead.
- `--enable-embedded-blake3` — Compiles the BLAKE3 hash from the copy inside crun's source instead
  of linking libblake3, which is not a port. On `auto` configure would choose the same, but only
  after looking for the library.
- `--disable-criu` — Builds no checkpoint and restore, the feature that saves a running container
  to disk and resumes it later. It needs CRIU, which is not a port; see
  [Features whose library has no port](../../../../docs/kdos/06-reference/known-gaps.md#features-whose-library-has-no-port).
- `--disable-shared`, `--enable-static` — Build `libcrun` as a static library only and link it
  into `crun`, so the program carries the library's code inside it. This is already the default
  of crun's configure (`LT_INIT([disable-shared])`); the recipe names it.

## Notes
crun parses its command line with `argp`, a set of functions that glibc provides and musl, the C
library KDOS is built on, does not. Configure stops with `argp functions not found` unless a
library supplies `argp_parse`, which is why [argp-standalone](#port-argp-standalone) is in
`depends`.

`kill-all-without-cgroup.patch` changes `crun kill --all`, and the kill inside
`crun delete --force`. With the patch they signal the container's own process and every process
descended from it when the container has no cgroup. Without it, a container that shares the host's
process namespace cannot be stopped on KDOS.

Why such a container has no cgroup, and why it needs `kill --all`:

- A rootless container under the `cgroupfs` manager gets no cgroup unless it is created with
  `--cgroup-parent`. Without that flag Podman passes no cgroup path, crun cannot create one
  inside a session cgroup that root owns, and it records an empty path.
- A container that shares the host pid namespace, as every [distrobox](#port-distrobox) box does
  (`--pid host`), is stopped through `kill --all`. A pid namespace is a container's private list
  of process numbers. Podman sends the stop signal itself with `--all` whenever the container has
  no pid namespace of its own and was not created with `--cgroups disabled`, so the container's
  first process is still alive when the patch collects the tree.

Unpatched, `kill --all` signals the container's own process alone and warns that the container
has no cgroup and no private PID namespace. Every process below it survives, and distrobox-init's
`sleep` loop is one of them.

What the patch does, when there is neither a cgroup nor a pid namespace:

- It finds the container's processes through the parent links in `/proc/<pid>/stat`, the file
  in which the kernel names each process's parent. It walks them breadth first from the
  container's process, up to 4,096 of them.
- It collects the whole tree before sending the first signal. A child whose parent dies is
  reparented to `conmon`, the monitor process podman runs beside each container, and could then
  not be found through the links.
- It signals every process in the tree, not only the first. A descendant left alive, such as
  distrobox-init's `sleep` loop, keeps the root filesystem's overlay mounted, and the next
  `podman start` or `distrobox enter` fails with `device or resource busy` until it exits.
- A `kill --all` that finds the process already gone succeeds, as the walk of an empty cgroup
  does. A stop that races the container's own exit is therefore not reported as a failure.

A process that `podman exec` or `distrobox enter` started descends from its own `conmon`, not from
the container's process, so it outlives the stop, as it does on any host without a delegated
cgroup.

The patch is to be offered upstream to crun.
