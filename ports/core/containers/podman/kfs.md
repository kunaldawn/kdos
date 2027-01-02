## About
Podman runs containers with no daemon and no root. Every KDOS [box]{.idx} is one of its containers,
driven by [kdos-appbox](#port-kdos-appbox). Its configuration is in
[containers-common](#port-containers-common).

## Flags
- `BUILDTAGS` — The whole tag list, in place of what upstream's scripts find on the build machine.
- `exclude_systemd_commands` — A tag from KDOS's patch: no `podman generate systemd`, `quadlet` or
  `auto-update`, which need systemd. Without the patch the tag does nothing and no error says so.
- `REMOTETAGS` — The list for `podman-remote`, which `BUILDTAGS` does not reach.
- `EXTRA_LDFLAGS="-s -w"` — Strips the programs that the makefile links with its own `-ldflags`; `GOFLAGS`
  reaches only the others.
- `LIBEXECPODMAN=/usr/lib/podman` — Where [catatonit](#port-catatonit) also installs.
- `GOMD2MAN=/usr/bin/go-md2man` — The port, and not a copy built from `test/tools`.

## Notes
- **Install target by target.** Plain `install` adds systemd units. What these targets still write for
  systemd, and the manual pages of Quadlet, are deleted after them.
- **`kdos-podman-api`** starts the API service when its socket does not answer, because nothing here
  starts it on demand. The service must not inherit the lock's file descriptor, or every later launch
  waits for it to exit.
- **Resource limits.** A rootless container with `--memory` or `--cpus` starts only in a cgroup the user
  may manage; see
  [Principles](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager).
- **The patch's documentation half** is KDOS's own; only the build tag is for upstream.
