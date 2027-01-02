## About

miniupnpc asks a home router to forward a port. [transmission](#port-transmission),
[ddnet](#port-ddnet), [ppsspp](#port-ppsspp) and [warzone2100](#port-warzone2100) link it.

## Flags

- `-DUPNPC_BUILD_SAMPLE=OFF` — leave out the `upnpc` client.

## Notes

Upstream always installs `external-ip.sh`, which runs `upnpc`. `build.sh` removes it.
