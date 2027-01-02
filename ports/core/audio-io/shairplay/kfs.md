## About

shairplay is a library that receives audio sent over [AirPlay]{.idx}. `kodi` links it as its AirPlay
audio receiver. The recipe builds a pinned commit, `_commit`.

## Notes

- Only the library and its headers are built. Upstream's `shairplay` program reads `airport.key`
  from its working directory, so it could not start as an installed command.
- The patch lets configure pass without `dns_sd.h`: the library loads `libdns_sd.so` at run time.
  Kodi does not use that path; it advertises through [avahi](#port-avahi).
- The patch edits `configure.ac`, so `autoreconf -fi` must follow it.
