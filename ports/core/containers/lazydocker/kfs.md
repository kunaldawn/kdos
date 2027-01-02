## About
[lazydocker]{.idx} shows containers, images, volumes and logs on one terminal screen. It speaks the
Docker API, which [podman](#port-podman)'s service also answers.

## Flags
- `-X main.version=$version` — Otherwise `lazydocker --version` says `unversioned`.

## Notes
The menu entry must run `kdos-podman-api lazydocker`, which starts podman's API service. Bare
`lazydocker` works only while that service runs; see
[Containers](../../../../docs/kdos/06-reference/configuration.md#containers).
