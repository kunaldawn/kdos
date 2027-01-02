## About

libev is a small event library. `indiserver`, the telescope server of [libindi](#port-libindi), is
built on it.

## Notes

- `build.sh` deletes `event.h`, because [libevent](#port-libevent) installs a file of that name and
  two packages cannot own one path. Programs include `ev.h`.
- There is no pkg-config file. A build finds libev by `ev.h` and `-lev`.
