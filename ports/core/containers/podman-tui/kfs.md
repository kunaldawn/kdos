## About
[podman-tui]{.idx} manages images, containers, pods, volumes and networks on one terminal screen,
through [podman](#port-podman)'s API service.

## Flags
- `-tags "remote containers_image_openpgp exclude_graphdriver_btrfs"` — Upstream's own tags. The last two
  avoid gpgme and the btrfs headers, so that the program builds with `CGO_ENABLED=0`.

## Notes
The menu entry must run `kdos-podman-api podman-tui`, which starts the service and gives a default
connection. Bare `podman-tui` has none until you add one.
