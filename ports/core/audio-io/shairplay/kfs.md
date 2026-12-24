## About

shairplay lets a program receive audio sent over [AirPlay]{.idx}, Apple's way of streaming sound
across a network. It is a free implementation, as a library, of RAOP, the AirPlay audio receiver
protocol. `libshairplay` accepts a stream from an Apple device or iTunes, decrypts it and decodes
its ALAC (Apple Lossless) audio. It then hands the samples to the program that links it.

In KDOS, `kodi` links it as the target of its AirTunes receiver.

The recipe builds a pinned commit of upstream's repository, which is one exact state of the
source. `_commit` names it, and the download is saved under the port's own version-stamped file
name.

## Notes

- **Only the library and its headers are built.** `build.sh` runs `make` in `include` and
  `src/lib` alone. Upstream also has a `shairplay` program, built when `configure` finds libao,
  an audio output library. That program reads `airport.key` from its working directory, so as an
  installed command it cannot start, and it is not built. The last two lines of `build.sh` check
  that the library and `raop.h` are in the package.
- **The patch is Kodi's.** `configure-dns-sd-check.patch` changes one check. Upstream's
  `configure.ac` requires `dns_sd.h`, the Bonjour header, whenever the system has `dlopen`, the
  function that loads a library while a program runs. Bonjour is Apple's system for announcing a
  service on the local network. The patch requires the header only where there is no `dlopen`.
  Building the library needs no Bonjour header, because the library opens `libdns_sd.so` at run
  time for its own service advertising. Kodi never calls that path: it advertises AirPlay through
  its own client of [avahi](#port-avahi), a free implementation of the same announcing. The patch
  edits `configure.ac`, so `autoreconf -fi` regenerates `configure` after it.
