## About
Plasma Mobile's terminal, for a touch screen. [konsole](#port-konsole) is the desktop's.

## Flags
- `--set-name` — Upstream calls the entry plain `Terminal`, the name that belongs to Konsole.

## Notes
`build.sh` writes `/usr/share/kdos/xdg/qmlkonsolerc`, which sets the colour scheme. Upstream's default,
`Breeze`, is built into Konsole and not found here. The terminal would fall back to black on white, on
which KDOS's prompt is unreadable.
