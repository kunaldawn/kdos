## Notes

Upstream links it fully static, and it must stay so: podman bind-mounts it into containers whose
root has no musl. It installs into `/usr/lib/podman`, one of podman's helper directories, never
`/usr/bin`.
