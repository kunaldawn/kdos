## About

The speech service of the desktop. Orca, KMouth, Dasher and Qt programs speak through it, with
[espeak-ng](#port-espeak-ng) as the only synthesiser.

## Flags

- `--disable-ltdl` — loads its one plugin with `dlopen`.
- `--enable-python` — the `speechd` module, without which Orca is silent.

## Notes

configure builds `sd_dummy`, `sd_festival` and other modules whatever you pass. `speechd.conf` names
no module, so the server starts every one it finds: `build.sh` deletes all but `sd_espeak-ng` and its
configuration. Check that list on a bump.
