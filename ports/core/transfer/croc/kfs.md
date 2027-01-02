## About

croc sends files between two machines with a code phrase. `/usr/bin/croc` is a wrapper that adds
`--local`, so a transfer stays on the local network. `kdos share` runs it.
`croc-relay` is the plain program, which can use the public relay.

## Flags

- `-tags croc_no_tailcat,ts_omit_webclient,ts_omit_debugeventbus` — Leaves out the Tailscale
  transport, `croc ssh`, and web assets that come minified.

## Notes

- **`kdos share` reads the code from the `CROC_SECRET=` line** that `receive-command.patch` prints.
  Keep that line at a bump.
- On Linux a receiver refuses a code on its command line, so the patch prints
  `CROC_SECRET=<code> croc --local`.
- `local-no-web-link.patch` leaves out the `getcroc.com` link, which cannot find a `--local` sender.
- `disable-update-check.patch` removes the release check of every transfer, which `--local` does not
  stop.
- A `--local` receive on the sending machine finds nothing, so test with two machines. Both need the
  firewall rules in `/etc/nftables.conf`.
