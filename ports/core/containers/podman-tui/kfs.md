## About
[podman-tui]{.idx} is a terminal interface for [Podman](#port-podman). You browse and manage
images, containers, pods, volumes, networks and secrets from one screen.

It is a client of the Podman API, not of the `podman` command, so it needs a running API service
to talk to.

It is a Go program built from its vendor bundle, an archive of the Go modules it depends on that
is made in advance so that the build needs no network. The bundle is the second `sha256 =` line
of the recipe (see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

## Flags
- `-tags "remote containers_image_openpgp exclude_graphdriver_btrfs"` — Build tags are words that
  switch optional parts of a Go program in or out at compile time. These three are the same tags
  as upstream's `Makefile` (`BUILDTAGS`). `remote` compiles the Podman bindings as an API client
  only, without the local container engine. `containers_image_openpgp` verifies image signatures
  with a pure-Go OpenPGP implementation instead of binding gpgme, a C library.
  `exclude_graphdriver_btrfs` leaves out the btrfs storage driver, which needs the btrfs C
  headers. The last two are what let the program build with `CGO_ENABLED=0`, the setting that
  forbids Go code from calling C, which upstream's `Makefile` also sets.

## Notes
The menu entry, *Containers*, runs `kdos-podman-api podman-tui` in a terminal. `kdos-podman-api`
is a wrapper script: it starts `podman system service` when nothing answers on the account's API
socket, and gives podman-tui a default connection to it.

Run bare, podman-tui has no connection until one is added, with `podman system connection add` or
in podman-tui's own system view. See
[Containers](../../../../docs/kdos/06-reference/configuration.md#containers).
