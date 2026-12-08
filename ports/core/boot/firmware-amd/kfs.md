## About

Firmware is code that a device driver loads into the hardware it drives. This port is AMD's share
of [linux-firmware](#port-linux-firmware), the collection of such files. It holds:

- the `amdgpu` and `radeon` graphics firmware;
- the firmware of the NPU, the neural processing unit (`amdnpu/`);
- the firmware of the security processor and of the TEE, the trusted execution environment
  (`amd/`, `amdtee/`);
- AMD's CPU microcode, the maker's updates to a processor's internal code, under `amd-ucode/`,
  which `090_initramfs.sh` puts into the early microcode archive.

That is 1,047 files and links, 49,740,843 bytes. The installation medium carries this port, for
the GPU and for the microcode.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
