## About

podman-compose runs a `compose.yaml` (or `docker-compose.yml`) with [podman](#port-podman). A
compose file describes several containers that belong together, each one called a service. The
program reads the file and starts each service as a rootless container through the podman
command, with no daemon and no API socket.

`podman compose` is podman's own front end to it: podman looks for a compose provider on `$PATH`,
and this is the one KDOS ships.

It is a single Python module. It reads the compose file with [python3-yaml](#port-python3-yaml)
and `.env` files with [python3-dotenv](#port-python3-dotenv).
