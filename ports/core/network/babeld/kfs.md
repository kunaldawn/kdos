## About
babeld is a routing daemon for networks that mix wired and wireless links, such as community meshes.
Its service starts only when `/etc/babeld.conf` is there.

## Notes
Keep `-I ''` in the service script. babeld refuses to start while its pid file exists, so after a
kill it would never come back.

Keep `-S` too. Without its state file, babeld only listens for three minutes after a start.

The makefile sets `CFLAGS` itself. The tree's flags go in through `CDEBUGFLAGS`.
