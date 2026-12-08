## About

linux-firmware is the collection of [firmware]{.idx} files for Linux. Firmware is a program that
runs inside a device and not on the machine's main processor. Many devices do not store their
own, so the device driver loads a file into the hardware it drives. The collection covers Wi-Fi
and Bluetooth chips, network cards, sound DSPs (digital signal processors) and, on most current
machines, the GPU, the graphics processor.

Without it a real machine has no Wi-Fi, no Bluetooth and, on most current graphics, no
accelerated display:

- `amdgpu`, the kernel's driver for AMD graphics, brings up no GPU without its blobs, as these
  binary files are called. The system then falls through to `simpledrm` on the EFI framebuffer,
  the plain screen the machine's own boot firmware set up. That display has no render node, the
  device file a program opens to draw with the GPU. So the compositor, the program that puts the
  windows on the screen, draws with the pixman software renderer, which works on the main
  processor. No application gets hardware EGL, the interface through which an application sets
  up drawing on the GPU.
- `xe`, and `i915` on the Intel graphics that submit work through the GuC, run nothing on the
  GPU without the GuC firmware. `xe` and `i915` are the kernel's two drivers for Intel graphics,
  and the GuC is a microcontroller inside the Intel graphics hardware.

This port is a meta, a package that installs nothing itself and exists for what it depends on. It
depends on the eleven ports that split upstream's tree between them, so
`kpkg install linux-firmware` or `sudo kdos update install linux-firmware` installs the whole
tree.

Eight of the eleven are split by vendor. The other three take a laptop's Wi-Fi, Bluetooth and
speaker amplifiers out of their vendor's port, so that the installation medium can carry them
without the rest of that vendor. Each port builds the same tarball and keeps its share.
[firmware-map](#port-firmware-map) builds it once more and records which port ships each file,
for [`kdos firmware sync`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-firmware).

The installation medium carries the seven ports most machines and most laptops need. Every
other one is a prebuilt package from the release's binary host, its store of packages that are
already compiled (see
[The base image](../../../../docs/kdos/03-architecture/packaging.md#the-base-image)).

| Port | Takes | Files and links | Bytes | On the medium |
|---|---|---|---|---|
| [firmware-intel](#port-firmware-intel) | `i915/`, `xe/`, `intel/` (iwlwifi, Bluetooth `ibt-*`, IPU, VPU, ISH, QAT, ice, the AVS and catpt DSPs), the top-level `iwlwifi-*` and `qat_*` links, `isci/` | 825 | 179,215,313 | yes |
| [firmware-amd](#port-firmware-amd) | `amdgpu/`, `radeon/`, `r128/`, `amd/`, `amdnpu/`, `amdtee/`, `amd-ucode/` | 1,047 | 49,740,843 | yes |
| [firmware-mediatek](#port-firmware-mediatek) | `mediatek/` and Ralink's top-level `rt2*`, `rt3*` and `rt73` files | 135 | 40,039,808 | yes |
| [firmware-realtek](#port-firmware-realtek) | `rtw88/`, `rtw89/`, `rtlwifi/`, `rtl_bt/`, `rtl_nic/`, `realtek/` | 169 | 10,742,646 | yes |
| [firmware-atheros](#port-firmware-atheros) | `ath10k/`, `ath11k/`, `ath12k/`, `qca/` | 353 | 70,408,619 | yes |
| [firmware-brcm](#port-firmware-brcm) | `brcm/`, `cypress/` | 142 | 12,332,752 | yes |
| [firmware-amplifier](#port-firmware-amplifier) | `cirrus/`, `cs42l43.bin`, `ti/audio/` and the TI amplifier links at the top | 2,929 | 6,136,520 | yes |
| [firmware-nvidia](#port-firmware-nvidia) | `nvidia/` | 507 | 114,317,252 | no |
| [firmware-qualcomm](#port-firmware-qualcomm) | the other `ath*/`, `ar3k/`, `qcom/` and Atheros' top-level `ath3k`, `ar5523`, `ar7010`, `ar9170`, `ar9271`, `carl9170`, `htc_*` and `wil6210` files | 115 | 15,695,301 | no |
| [firmware-broadcom](#port-firmware-broadcom) | `bnx2/`, `bnx2x/`, `tigon/` | 21 | 2,567,735 | no |
| [firmware-misc](#port-firmware-misc) | everything else: Marvell, Mellanox, Netronome, QLogic and Chelsio server networking, TV tuners, older Wi-Fi | 953 | 118,171,243 | no |

The bytes are the files each package installs, measured from a build of upstream's 20261124
release. Each package also carries the licence texts, 1,040,417 bytes. The medium's seven come to
368,616,501 bytes and the four left off it to 250,751,531. The three laptop ports add
91,999,142 bytes to the medium, licence texts included.

AMD's CPU microcode, the updates a processor loads for its own internal code, is in
firmware-amd, under `amd-ucode/`. `090_initramfs.sh` concatenates it into the early microcode
archive (see [Microcode](../../../../docs/kdos/03-architecture/boot-and-init.md#microcode)), so
the medium always carries firmware-amd.

The files are code for another processor, so nothing here compiles them. They are one of the
payloads that are installed as upstream publishes them; see
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

## Notes

Every port of the split, and firmware-map, names the same source file,
`linux-firmware-$version.tar.xz`, with the same checksum, and its `version` equals this port's.
All of them carry `group = linux-firmware`, so the version checker offers the set only as one
bump (see
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source)).

They share one `build.sh`, byte for byte. `testing/preflight.sh` fails a port whose copy differs
from firmware-map's, a vendor the rule names that is not a port, and a port of the split this
meta's `depends` leaves out. That one script does six things:

1. It installs every file and link upstream's `WHENCE` lists into a staging tree, a scratch
   directory, with upstream's own `copy-firmware.sh --zstd`. Each `File:` entry lands
   compressed as `<name>.zst` and each `RawFile:` entry, the AMD microcode among them,
   uncompressed. The kernel decompresses the files as it loads them: the
   [linux](#port-linux) port's `kdos.config` sets `CONFIG_FW_LOADER_COMPRESS` and
   `CONFIG_FW_LOADER_COMPRESS_ZSTD`, and a kernel built without them finds none of these files.
   [zstd](#port-zstd) is in each port's `depends` for this.
2. It deletes the firmware no x86 kernel loads:
   - Under `qcom/`, every entry except `aic100`, `aic200`, `qdu100`, the `sdx*` directories and
     the `prog_firehose_*` files, which are the Qualcomm firmware kept as loadable by an x86
     kernel. Every top-level symlink into `qcom/` that this leaves without a target goes too. A
     symlink is a file that points at another file.
   - Of the Mellanox Spectrum switch firmware, every `mlxsw_spectrum*.mfa2` except one version
     for each of the first three Spectrum generations. The one kept is the file the kernel's
     `mlxsw` driver names in its `MLXSW_SP1_FW_FILENAME`, `MLXSW_SP2_FW_FILENAME` and
     `MLXSW_SP3_FW_FILENAME`. The driver requests that exact file and no other. Every Spectrum-4
     image goes, because the driver names no firmware file for that generation.
   - Of the Marvell Prestera firmware, the two oldest images, `v2.0` and `v3.0`, which the
     kernel's driver never asks for. It asks for its supported version, `v4.1`, and falls back
     only to the one before it, `v4.0`.
3. It fails if any symlink in the staging tree is left without a target.
4. It gives every file and link to one port with `fw_vendor`, a shell `case` over the path
   relative to `/lib/firmware`. The first match wins, and anything unmatched goes to
   firmware-misc. The laptop ports' patterns come before their vendor's, which would otherwise
   match the same paths: `ath10k/`, `ath11k/` and `ath12k/` before firmware-qualcomm's
   `ath[0-9]*/`. A link is given to the vendor of the file it resolves to, never by its own
   path. So the top-level `iwlwifi-*` links travel with `intel/iwlwifi/` and the TI amplifier
   links at the top with `ti/audio/`, and no package holds a link to another package's file. The
   vendor port's build fails if one does.
5. In a vendor port, it copies the files and links that are its own into `$PKG/lib/firmware`.
   It fails when there are none, which is what a misspelt vendor in the rule produces. In
   firmware-map, it writes one `<port> <path>` line per file and link instead, to
   `/usr/share/kdos/firmware-map`. The path is written without `.zst`, as a driver requests it,
   and the lines are sorted by path.
6. It installs `WHENCE`, the top-level licence files and the `LICENSES/` directory into
   `/usr/share/licenses/<port>`, and fails if `WHENCE` names a licence file that is not there.

The `mlxsw` versions kept are the kernel's choice, written into `build.sh` as a list of files to
keep. When a new [linux](#port-linux) names different versions, that list has to follow it, or
the firmware the new driver requests is among the files deleted. The Prestera images are deleted
by name, so a kernel that asks for a newer one is unaffected.

A rule moved from one vendor to another changes which package owns the files, so every port of
the set is rebuilt together, as a version bump does.

Each vendor port names `linux-firmware` in `replaces`, the recipe key that lets a package take
over files another package owns. On a root whose `linux-firmware` package still owns the files,
the vendor port takes them instead of being refused, and the meta's own upgrade then installs no
files. `replaces` otherwise asks for the replaced package to be in `depends`. The meta cannot be
in the vendor ports' `depends`, because it depends on them. It owns no path, so installing it
again never contends with them.

Each laptop port also names the port its files were split from in `replaces`: firmware-atheros
names firmware-qualcomm, firmware-brcm names firmware-broadcom and firmware-amplifier names
firmware-misc. On a root whose older vendor package still owns those paths, the laptop port takes
them whichever of the two is installed first. The vendor port's own upgrade does not ship those
paths, so it neither contends for them nor deletes them. The vendor port is not in the laptop
port's `depends`, because that would put the whole vendor on the medium. Nothing reinstalls an
older vendor package that still holds the paths, which is the one install the takeover refuses.

The packages install into `/lib/firmware`. `/lib` is a link to `/usr/lib` in the KDOS root, so
the files land in `/usr/lib/firmware`, the directory the image phase reads microcode from.
