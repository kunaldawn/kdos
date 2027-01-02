## About
`ping`, `arping`, `tracepath` and `clockdiff`.

## Flags
- `-DNO_SETCAP_OR_SUID=true` — `ping` needs no privilege, because `/etc/sysctl.conf` opens ICMP
  sockets to every user. `arping` and `clockdiff` need root.
- `-DUSE_IDN=false` — musl refuses the `AI_IDN` flag. With IDN on, every lookup fails with
  `Invalid flags`, a numeric address included.
- `-DBUILD_MANS=false` — The release carries the manual pages already built in `doc/`, and `build.sh`
  installs them.
