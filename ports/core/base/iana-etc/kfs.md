## About
iana-etc holds three [network databases]{.idx}: `/etc/services`, `/etc/protocols` and `/etc/rpc`,
which turn names into port, protocol and RPC numbers. `build.sh` makes them from IANA's own registry
files.

## Notes
`version` is the newest `<updated>` date in the three XML files. To refresh the tables, set a new
version, fetch, and replace all three hashes.

The `rpc` step needs `gawk` by name: it deletes a whole array and takes an array's length, which not
every `awk` can.

IANA's `rpc` list lacks `portmapper`, `sunrpc`, `rstatd`, `rusersd`, `mountd` and `rwalld`. The step
adds them, because `rpcbind` and older tools look them up.

If IANA changes the XML layout, the tables come out empty and every lookup on the system fails. The
checks at the end of `build.sh` stop the build for that; keep them.
