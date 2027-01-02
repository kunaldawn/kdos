## About

CNCjs controls a CNC machine from the browser. The port builds the server and its web client, not
upstream's Electron application. The desktop entry runs the server; open `http://localhost:8000`.

## Flags

- `--legacy-peer-deps` — Upstream pins a peer that npm refuses. `npmflags` has the same word;
  without it here, npm resolves another tree than the bundle's.
- `--nodedir` — Build against the installed node's headers, not a downloaded copy.
- `--host 127.0.0.1` — In the desktop entry: without it the server offers the machine's controls to
  the whole network.

## Patches

- `no-update-check.patch` — Sets the default of `checkForUpdates` to `false`; a choice saved on the About settings page still wins.

## Notes

- **Prebuilt binaries.** npm puts binaries compiled elsewhere into the bundle. `build.sh` deletes
  them, and builds the serial port module with `node-gyp`; without that the server opens no machine.
  Look for new ones at each version.
- **A new version needs a new bundle.** Its `package-lock.json` is what `npm prune --offline` reads.
- **The build steps** are those of upstream's `scripts/build-prod.sh`, without Yarn. Compare them at
  each version.
