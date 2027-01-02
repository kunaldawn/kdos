## About
Intel's share of [linux-firmware](#port-linux-firmware): graphics (`i915` and `xe`), Wi-Fi, Bluetooth,
cameras and sensors. It is on the installation medium. Without it Intel graphics from Gen12 on draw
nothing on the GPU, and Intel Wi-Fi does not come up. The SOF audio firmware is in
[sof-firmware](#port-sof-firmware).

## Notes
`build.sh` is the same file in every port of the set. Read the [linux-firmware](#port-linux-firmware)
note before you change it.
