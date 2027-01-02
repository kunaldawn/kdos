## About
crun is the [OCI runtime]{.idx} that starts a container's processes for [podman](#port-podman) and
[buildah](#port-buildah). Every
[boxed application](../../../../docs/kdos/04-programs/kdos-appbox.md) starts through it.

## Flags
- `--disable-systemd` — Without it configure stops with `Missing libsystemd headers`.
- `--enable-embedded-blake3` — libblake3 is not a port.
- `--disable-criu` — No checkpoint and restore: CRIU is not a port.

## Notes
- **Configure stops with `argp functions not found`** without [argp-standalone](#port-argp-standalone).
- **`kill-all-without-cgroup.patch`.** A rootless container started outside the user's own login
  session, such as over ssh, has no cgroup. Unpatched, a stop kills only the first process of a
  [distrobox](#port-distrobox) box. What is left holds the root filesystem, and the next start fails
  with `device or resource busy`.
- **`exec-outside-cgroup.patch`.** An unprivileged process cannot move into a cgroup of another login
  session. Unpatched, entering a running box from a second login fails on `cgroup.procs: Permission
  denied`. Patched, the process stays in the caller's cgroup, so the container's limits and its stop do
  not reach it.
- **When a release refuses a patch**, test both cases on a booted image before you drop it. Neither is
  upstream.
