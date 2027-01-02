## About
`trip`, a continuous traceroute and ping that shows the loss, latency and jitter of each hop.

## Notes
`trip` opens raw sockets, and the package gives it no privilege. Run it as root, or run
`setcap CAP_NET_RAW+p /usr/bin/trip`, again after every upgrade. `--unprivileged` works on macOS only.
