## About
An anti-virus engine: `clamscan`, the `clamd` daemon, `clamonacc`, which scans files as they are opened,
and `freshclam`. No signature database ships. Run `freshclam` once as root before the first scan.

## Flags
- `-DAPP_CONFIG_DIRECTORY=/etc/clamav`, `-DDATABASE_DIRECTORY=/var/lib/clamav` — Upstream's defaults
  are under `/usr`.
- `-DENABLE_MILTER=OFF` — libmilter is not a port.
- `-DENABLE_SYSTEMD=OFF` — Installs no units.
- `-DENABLE_EXTERNAL_MSPACK=ON` — Use the [libmspack](#port-libmspack) port.
- `-DHAVE_SYSTEM_LFS_FTS=ON` — The probe does not link `libfts`, so on musl it always fails. With the
  answer given, `clamonacc` uses [musl-fts](#port-musl-fts).

## Patches
- `link-fts.patch` — Links `clamonacc` with `libfts`, which the switch above needs.

## Notes
- cargo is run by ClamAV's CMake, so the Rust settings are exported. The crates come in upstream's own
  tarball.
- `freshclam` does not start without a configuration, and upstream installs only samples. `build.sh`
  writes `/etc/clamav/freshclam.conf`.
- `freshclam` run as root switches to the account `clamav` and exits if there is none.
  `postinstall.sh` creates it.
- `clamsubmit`, which uploads samples to Cisco, is removed.
