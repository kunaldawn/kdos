## About
containers-common is KDOS's own port. It writes `/etc/containers`, the configuration that
[podman](#port-podman), [buildah](#port-buildah) and [skopeo](#port-skopeo) share.
[Containers](../../../../docs/kdos/06-reference/configuration.md#containers) lists what each file sets.

## Notes
- **No systemd.** `cgroup_manager = "cgroupfs"` and `events_logger = "file"`: the other choices need
  systemd's cgroup delegation and its journal.
- **`mount_program` must stay.** A live session's home is on an overlay, and the kernel does not stack
  an overlay's writable layer on another. [fuse-overlayfs](#port-fuse-overlayfs) mounts it instead;
  see [Storage drivers](../../../../docs/kdos/04-programs/kdos-appbox.md#storage-drivers).
- **`policy.json` must exist**, or every pull is refused. It is upstream's default and checks no
  signature; see
  [Containers](../../../../docs/kdos/03-architecture/security-model.md#containers).
