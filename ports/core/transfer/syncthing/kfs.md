## About

Syncthing keeps folders the same on several machines, with no server. KDOS gives a new user a
configuration that stays on the local network: no global discovery, relays or port mapping. The menu
entry runs the `kdos-syncthing` wrapper, which installs it.

## Flags

- `EXTRA_LDFLAGS=-s` — `build.go` writes the linker flags itself and adds only `-w`.
- `-no-upgrade` — Compiles the self-upgrade out.
- `-version "v$version"` — The program would otherwise call itself `unknown-dev`.

## Notes

- **At a bump, compare `version="52"` in `syncthing-offline.xml` with Syncthing's `CurrentVersion`**
  and move it too. With an older number Syncthing migrates the file.
- The file holds only the keys that differ: Syncthing reads it over its own defaults and makes the
  machine's identity at the first start.
- `kdos-syncthing` must look for a configuration where Syncthing does, in the same order, and must
  never touch one that exists.
- The tarball also has pages for the discovery and relay servers, which are not built. Install only
  `syncthing*`.
