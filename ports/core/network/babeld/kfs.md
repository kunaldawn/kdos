## About
babeld is a routing daemon: a background program that agrees with the other routers on a network
which way each packet should go. It is the reference implementation of Babel, a distance-vector
routing protocol for networks that mix wired and wireless links, such as community meshes. In a
distance-vector protocol, each router tells its neighbours how far it is from every destination it
knows.

The service script `31_babeld` starts babeld only once `/etc/babeld.conf` exists and is not empty,
so an image that routes nothing runs nothing.

## Flags
- `-I ''` — Tells babeld to write no pid file, the file a daemon records its process number in.
  babeld opens its default, `/var/run/babeld.pid`, with `O_EXCL`, which makes the open fail when
  the file already exists. A file left by a babeld that was killed therefore makes the next one
  exit at once, and the supervisor, the program that restarts a service when it exits, would
  restart it every few seconds. The supervisor already knows the daemon's pid and keeps it in
  `/run/kdos-svc.babeld.pid`.
- `-S /var/lib/babeld/state` — Names the file where babeld keeps what it needs across a restart.
  The file is in a directory the package creates, and takes the place of upstream's default
  `/var/lib/babel-state`. When the file is missing, a started babeld runs in passive mode for
  three minutes, and its neighbours may ignore it at first.
