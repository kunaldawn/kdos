## About

KDNSSD finds and announces services on the local network, through `avahi-daemon`. The games built on
[libkdegames](#port-libkdegames) find opponents with it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Avahi=ON` — Requires [avahi](#port-avahi). Without it upstream
  builds a library that finds nothing.
