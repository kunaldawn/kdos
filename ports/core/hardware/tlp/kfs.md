## About

TLP sets a laptop's power management from `/etc/tlp.conf` and `/etc/tlp.d/`: at boot, when the power
source changes, and around a suspend. It is not a daemon. Plasma's power profiles reach it through
[tlp-pd](#port-tlp-pd).

## Flags

- `TLP_WITH_SYSTEMD=0` — Installs no systemd unit or sleep hook.
- `TLP_WITH_ELOGIND=1` — Installs the hook that [elogind](#port-elogind) runs around a suspend.
  Without it, a laptop that wakes on the other power source keeps its old profile.
- `TLP_NO_INIT=1` — Installs no init script; `55_tlp.sh` is KDOS's.

## Notes

Give both `make` lines the same paths: the first writes them into the scripts, the second installs
there.

`TLP_ELOD` must name the `system-sleep` directory under the `libexecdir` of the elogind recipe.

Bump this port and [tlp-pd](#port-tlp-pd) together.

TLP owns the battery charge thresholds. `50-kdos.rules` refuses PowerDevil's two writes, because TLP
would overwrite them. Set a threshold in `/etc/tlp.d`.
