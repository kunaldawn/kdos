## About

libmusicbrainz5 asks the [MusicBrainz]{.idx} web service about a disc, an artist or a track.
[libkcddb](#port-libkcddb) uses it, and through that [k3b](#port-k3b), [audex](#port-audex) and
[audiocd-kio](#port-audiocd-kio) look up the track names of an audio CD.

## Patches

- `custom-command-inc-depends.patch` — Names the seven `c-int-*.inc` files in a `DEPENDS`, where CMake expands no wildcard and Ninja stops on a file called `*.inc`.
- `libxml2-const-error.patch` — Includes `<libxml/parser.h>` and holds the result of `xmlGetLastError()` as `const`, as current libxml2 declares it.
