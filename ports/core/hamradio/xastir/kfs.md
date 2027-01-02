## About
Xastir maps APRS, the positions, weather and messages that amateur stations send. It receives from a
radio modem, from [direwolf](#port-direwolf) or from the internet. It is a Motif program and runs under
Xwayland.

## Flags
- `--without-ax25` — The kernel has no AX.25; a modem connects over KISS.
- `--without-festival` — Not a port, so there is no speech.
- `--without-imagemagick` — Keeps configure from falling back to it from
  [graphicsmagick](#port-graphicsmagick).
- `--without-postgis`, `--without-mysql` — No databases.

## Notes
**Keep the `grep` lines after configure.** A missing library does not stop it: the feature is left out.
The lines check each one in `config.h`.
