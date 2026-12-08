## About
[lazydocker]{.idx} is a terminal interface for containers. It shows containers, images, volumes
and their logs and statistics on one screen, with single keys for the common actions.

It speaks the Docker API, the interface Docker's own tools use to give orders to a container
engine. [Podman](#port-podman)'s API service also serves that interface, so on KDOS lazydocker
manages Podman's containers.

It is a Go program built from its vendor bundle, an archive of the Go modules it depends on that
is made in advance so that the build needs no network. The bundle is the second `sha256 =` line
of the recipe (see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

## Flags
- `-X main.version=$version` — Sets the version that `lazydocker --version` reports. It sits
  inside the one `-ldflags` string, the options Go hands to its linker, and `-X` gives a variable
  in the program a value at link time. Upstream's release builds stamp the version the same way
  (`.goreleaser.yml`). Unstamped, `main.go` falls back to the commit Go records from a git
  checkout. The unpacked tarball has none (the tree's `GOFLAGS` also carries `-buildvcs=false`),
  so the program would report `unversioned`.

## Notes
The menu entry runs `kdos-podman-api lazydocker` in a terminal. `kdos-podman-api` is a wrapper
script: it starts `podman system service` when nothing answers on the account's API socket, and
points `DOCKER_HOST`, the variable a Docker client reads to find the API, at that socket.

Typed at a prompt, `lazydocker` reaches the socket only while a service is already running. See
[Containers](../../../../docs/kdos/06-reference/configuration.md#containers).
