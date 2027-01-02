## About

KWeather shows the forecast for the places you save, through [kweathercore](#port-kweathercore). It
also installs a Plasma widget and a KRunner plugin.

## Flags

- `-D BUILD_PLASMOID=ON`, `-D BUILD_KRUNNER=ON` — Upstream's defaults, named so that neither can
  drop out.

## Notes

Plasma and KRunner load the two plugins but are not in `depends`: this port is built before the
session, and
[cannot depend on it](../../../../docs/kdos/05-developer/writing-ports.md#which-phase-lists-a-port).
