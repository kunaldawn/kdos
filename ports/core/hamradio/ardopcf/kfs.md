## About
[ardopcf]{.idx} is a modem for amateur radio that runs on a sound card. It speaks ARDOP, a
protocol for sending data over radio as audio tones. [Pat](#port-pat) drives it to send and
receive Winlink email over HF radio, the shortwave bands. ardopcf also serves a web page that
shows its status.

## Notes
`series = 1` in the recipe holds the port on the 1.x releases. The repository also carries the
tag `2.0.3.2.1`, which is older than the 1.0.4 releases: it marks the point in 2024 where
ardopcf forked from `ardopc`, and its version number is `ardopc`'s. Without the hold, the tool
that checks ports for new upstream versions offers that tag as the newest release. See
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
