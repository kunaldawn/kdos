## About

Firmware is code that a device driver loads into the hardware it drives. This port is Intel's
share of [linux-firmware](#port-linux-firmware), the collection of such files. It holds:

- the GuC, HuC and DMC firmware that the graphics drivers `i915` and `xe` load;
- the `iwlwifi` Wi-Fi firmware with its top-level links;
- the Bluetooth `ibt-*` files;
- the IPU camera, VPU, ISH sensor-hub, QAT, `ice` and audio DSP firmware under `intel/`.

That is 825 files and links, 179,215,313 bytes. The installation medium carries this port.
Without it Intel graphics from Gen12 on run nothing on the GPU and Intel Wi-Fi does not come up.
The SOF audio firmware is a separate upstream, [sof-firmware](#port-sof-firmware).

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
