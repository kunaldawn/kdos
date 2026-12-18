## About
containers-common holds the configuration that the container tools share. It is a port of KDOS's
own, with no upstream source: its recipe writes `/etc/containers`, the directory that
[podman](#port-podman), [buildah](#port-buildah) and [skopeo](#port-skopeo) all read. One package
owns that directory and all three depend on it.

The directory holds four files:

- `containers.conf` configures the engine, the part that runs containers.
- `storage.conf` configures the image store, where images and containers are kept on disk.
- `registries.conf` says where to look for an image that is named without a registry.
- `policy.json` is the image trust policy.

What each file sets is tabled in
[Containers](../../../../docs/kdos/06-reference/configuration.md#containers).

## Notes
Each value follows from something else in the system:

- `cgroup_manager = "cgroupfs"` has the engine manage cgroups, the kernel's groups for limiting
  and counting a set of processes, through the cgroup filesystem itself, because there is no
  systemd to delegate a cgroup. `events_logger = "file"` is set for the same reason, there being
  no journal.
- `runtime = "crun"`, `network_backend = "netavark"` with `firewall_driver = "nftables"`, and
  `default_rootless_network_cmd = "pasta"` name the ports the tree carries:
  [crun](#port-crun), [netavark](#port-netavark) with [aardvark-dns](#port-aardvark-dns), and
  [passt](#port-passt).
- `storage.conf` pins the overlay driver, mounted through
  [fuse-overlayfs](#port-fuse-overlayfs), which is the one `depends` entry. An overlay is a
  filesystem that stacks a writable layer over read-only ones. A live session's home sits on the
  boot overlay, and the kernel will not stack an overlay's writable layer on another, so the
  mount is made by fuse-overlayfs instead. See
  [Storage drivers](../../../../docs/kdos/04-programs/kdos-appbox.md#storage-drivers) for when
  an installed system switches a user to the kernel's own driver.
- `policy.json` is upstream's default, `insecureAcceptAnything`, which checks no signature. The
  file has to exist: without any `policy.json` every pull refuses to start. See
  [Containers](../../../../docs/kdos/03-architecture/security-model.md#containers) in the security
  model.
