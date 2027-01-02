## About

fx2lafw is the firmware for logic analysers built on Cypress's FX2 chip.
[libsigrok](#port-libsigrok) uploads it when such a device is opened; without it a scan lists the
device and it cannot be used. [sdcc](#port-sdcc) compiles it. Nothing in the package runs on the
host.

## Patches

- `sdcc-syntax.patch` — Writes `__at (...)` and `__interrupt(N)` with the parentheses that sdcc 4.2.3 and later require.
