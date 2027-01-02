# Why KDOS

This chapter helps you decide whether to try KDOS. [How KDOS differs](how-kdos-differs.md) compares
it with other distributions, and [Decisions](decisions.md) argues the close choices.

## What KDOS is

KDOS is a Linux distribution for x86_64 machines. It is compiled from source on
[musl](../06-reference/glossary.md#musl), its desktop is KDE Plasma, and its updates are signed
images written into a second [root slot](../06-reference/glossary.md#root-slot).

It has two aims. The software written for it (the package manager, the `kdos` command, the daemons,
the installer) should be small enough for one person to read. Everything around that software,
Plasma included, should be compiled here from source whose hash is fixed in this repository.

Applications that do not fit the second aim run outside the system, in a container called a
[box](../06-reference/glossary.md#box). Nothing from a box is part of the host.

The software comes in three rings:

| Ring | In the repository | Holds |
|---|---|---|
| Core | `ports/core/`, about 2,500 [ports](../06-reference/glossary.md#port) | The C library, the userland, the toolchains, Plasma, the kernel and the native applications |
| Desktop | `src/`, about 50 ports | KDOS's own software |
| Outer | `src/system/kdos-appbox/catalogue`, about 90 applications | Debian packages, installed into a box on the machine that asks for them |

[Architecture overview](../03-architecture/overview.md) shows how these run together.

## Built from source, with named exceptions

Every package on the host is compiled in this repository. No package is taken from another
distribution. The [exceptions](#what-is-not-built-from-source), such as firmware, are listed in full
at the end of this chapter.

You do not have to compile anything yourself. The ISO carries the *base*: the ports that
[`ports/base`](../../../ports/base) names and what they depend on. Every other port is prebuilt in
the release's signed [binhost](../06-reference/glossary.md#binhost). If you prefer to compile,
`kdos update install --source <port>` and `kdos update apply --source` build the same recipes on
your machine.

## KDOS can build KDOS

The compiler that builds KDOS is one that KDOS built: the build runs in the KDOS SDK, an image of
the previous release's own build tools, pinned in `ports/sdk.idx`. The first SDK came from a tree
built in Alpine 3.23. A tree that pins no SDK still starts from that image.

You can rebuild any single package on a running machine, the compiler and the kernel included:

```sh
sudo kdos update install --source <port>   # build one port here
sudo kdos update fetch                     # get the newest signed recipes
sudo kdos update apply --source            # rebuild every package that is behind them
```

The compilers are not on the ISO. Each is installed prebuilt from the binhost the first time a build
needs it. Once its sources and build tools are present, a package builds offline.

[`kdos rebuild`](../04-programs/kdos-command.md#kdos-rebuild) rebuilds the whole system, from the
cross toolchain to the ISO, with no network:

```sh
kdos rebuild /mnt/disk/rebuild             # every phase
kdos rebuild --iso-only /mnt/disk/rebuild  # the image phase only
kdos rebuild --dry-run /mnt/disk/rebuild   # print the plan and stop
```

The directory must be on a real disk with at least 25 GB free. The command needs the sources, which
the default ISO does not carry. Use a medium made with `make build KDOS_ISO_SOURCES=1`, or name a
checkout in `KDOS_SOURCES`. A full rebuild has not yet been carried through every phase, so treat it
as untested.

## The repository builds offline

`make fetch` is the one step of a build that uses the network, apart from the first build of the
builder image. `make build` then runs in a container with no network, so a recipe that tries to
download something fails at once.

```sh
make fetch        # the one networked step
make fetch-check  # offline: what is missing or corrupt
make build        # no network
```

Every source file is checked against the SHA-256 in its recipe. The files are kept in the KDOS
source archive as well as upstream, so a recipe keeps building after its upstream URL disappears.
See [Decisions](decisions.md#upstream-archives-are-hash-checked-release-assets).

## Native applications, and boxes for the rest

Most graphical applications are native ports, compiled here with the toolkit each is written in. The
ISO carries Firefox ESR, the everyday KDE applications, Calligra, GIMP, Kdenlive, games and
emulators. The rest install from the binhost, one at a time or as one of the groups in
`ports/groups`.

What KDOS does not port is in the catalogue. Installing one runs podman and apt on your machine,
which takes minutes, and the application then runs in its own rootless container. It has a menu
entry, opens its file types and starts from a terminal by name. See
[Applications](../02-user-guide/applications.md).

Discover finds all of them. It can also install Flatpaks, once you have added a source for them;
KDOS configures none.

## Who should run KDOS

It suits you if:

- you want to change the package manager, the installer or the way the desktop is put together;
- you want every program on the machine built from source you can read; or
- you want to keep a source for the exact system you run, and be able to rebuild it offline.

KDOS expects you to be at ease with a build log and a recipe. It is the wrong choice if you need
broad hardware support, a very large package archive, commercial support, or a system that stays out
of your way.

## The trade

You get a system you can inspect from end to end and rebuild on the machine itself. In exchange you
do the work of a maintainer. When a port needs a newer version, you bump it. When a build fails, you
read the log and fix the recipe. When hardware needs a kernel option, you set it and rebuild.

[Writing ports](../05-developer/writing-ports.md) and
[Build troubleshooting](../05-developer/build-troubleshooting.md) cover that work.

## What is deliberately absent

| Absent | Instead |
|---|---|
| systemd's init, units and service manager | sysvinit, `ksvc` and elogind. [Principles](principles.md#no-systemd-init-units-or-service-manager) lists every replacement |
| The Xorg server and X11 sessions | Wayland, with Xwayland for programs that need X |
| A Flatpak source | The `flatpak` command and Discover's support are in the base; you add a source such as Flathub yourself |
| "Get New…" buttons | A reviewed set of wallpapers, colour schemes and KWin scripts in the base |
| Telemetry | No KDOS program sends usage data. A boxed application behaves as its publisher made it |

## What is not built from source

This is the complete list of what the host installs without compiling it here. Each entry belongs to
one of five classes, and each fetched file is pinned by its SHA-256. A new port that carries a
prebuilt file must fit one of them; [Writing ports](../05-developer/writing-ports.md) says how.

### Firmware and code for another processor

This code runs on a device, a GPU, or an emulated or guest machine, never as a host program. For
most of it no source is published.

| Port | Prebuilt payload |
|---|---|
| `linux-firmware`'s `firmware-intel`, `-amd`, `-nvidia`, `-nvidia-live`, `-realtek`, `-mediatek`, `-broadcom`, `-qualcomm`, `-misc` | Device firmware, less [what no x86 kernel loads](../06-reference/known-gaps.md#linux-firmware-leaves-out-what-an-x86-kernel-cannot-load) |
| `intel-ucode`, `sof-firmware` | Intel CPU microcode; Intel audio DSP firmware |
| `linux` | `wlc_hybrid.o_shipped`, the closed object in Broadcom's `wl` Wi-Fi driver. It runs inside the kernel, and only on a machine with a BCM4360, BCM4352 or BCM43142 |
| `meshtastic-firmware`, `rnode-firmware` | Images to flash onto LoRa radios |
| `wine-mono`, `wine-gecko` | Wine's .NET runtime and HTML engine, which are Windows code |
| `intel-media-driver`, `vpl-gpu-rt`, `libva-intel-driver` | GPU kernels |
| `alsa-ucm-conf` | Coefficients loaded into audio DSPs |
| `espflash`, `probe-rs`, `python3-esptool`, `openfpgaloader` | Flasher stubs and bridge bitstreams |
| `libperseus-sdr` | The receiver's firmware and FPGA bitstreams |
| `fuse-emulator`, `vice`, `openmsx`, `amiberry`, `libretro-melonds`, `mgba`, `libretro-mgba` | Guest ROMs and free replacement BIOSes |
| `dosbox-staging` | The DOS programs on its `Y:` drive and FreeDOS keyboard drivers |
| `qemu` | EDK2 for the riscv64 `virt` machine. Its other guest firmware is compiled here |

The live medium carries the firmware most machines need. `kdos firmware sync` installs the rest that
your hardware asks for.

`wireless-regdb` generates its database here. Only upstream's signature over it is taken, and the
build fails if the two do not match.

### Bootstrap seeds

A compiler written in its own language needs an earlier copy of itself to start. Each seed is used
only to build and is never installed.

| Port | Seed |
|---|---|
| `rust` | Upstream's previous `rustc`, `rust-std` and `cargo` |
| `go` | Upstream's Go 1.25.9 |
| `zig` | `stage1/zig1.wasm`, inside its source |
| `ghc` | Upstream's static GHC 9.10.3 for musl |
| `openjdk` | Adoptium's Temurin 25 JDK for musl |
| `ocaml` | `boot/ocamlc` and `boot/ocamllex`, inside its source |
| `kodi` | Apache Groovy and two Commons jars, which generate its add-on bindings |

### Compiled font data

Upstream publishes these faces already built, and their sources need tools KDOS does not have:

- **Font ports:** `noto-fonts`, `noto-fonts-extra`, `noto-cjk`, `nerd-fonts-symbols`,
  `ttf-jetbrains-mono`, `font-carlito`, `font-caladea`, `font-droid-fallback`, and the faces in
  `texlive`.
- **Faces inside an application:** `mupdf`, `matplotlib`, `seqkit`, `kodi`, `koreader`, `qcad`,
  `freecad`, `f3d`, `solvespace`, `stellarium`, `openboard`, `mupen64plus`, `ppsspp`, `dosbox-x`,
  `retroarch-assets`, `uosc` and `qtforkawesome`.

`ttf-dejavu`, `terminus-font`, `terminus-ttf`, `noto-emoji`, `font-liberation`,
`font-adobe-75dpi`, `font-cursor-misc` and `font-misc-misc` are compiled here.

### Data with no other source form

These files are the form their authors publish, so there is nothing earlier to build them from.

| Kind | Ports |
|---|---|
| Text and tables | `hwdata`, `iso-codes`, `docbook-xml`, `docbook-xsl`; `perl-xml-parser`'s encoding maps; `fcitx5-chinese-addons`' pinyin and stroke tables; `john`'s `.chr` files; `josm`'s tag2link index; `koreader`'s CA bundle; `kdos-tools`' vulnerability table, made from Alpine's and the kernel's own |
| Trained models | `tessdata-eng`, `whisper-model-base-en`, `digikam`'s face models, `piper`'s Arabic and Hebrew models, `stockfish`'s network, `rnnoise`, `freedv-gui` |
| Maps and lookup data | `organicmaps`' world maps and style tables, `sniffnet`'s country and ASN databases |
| Sound | `fluidr3-gm-sf3`, and `alsa-utils`' `speaker-test` samples |
| Games and learning | `gcompris`' pictures, voices and music; `openttd-opengfx`, `openttd-opensfx`, `openttd-openmsx`; `xonotic-data`; `stk-assets`; `devilutionx`; `retroarch-assets` |
| Chip data | `picotool`'s copy of the last 512 bytes of each RP2350 boot ROM |

`iana-etc` and `ca-certificates` are not in this class: their tables are generated here from the
registries and NSS's `certdata.txt`.

### JavaScript built upstream

Each of these ships the output of a JavaScript bundler. Rebuilding one needs its whole npm
dependency tree.

| Port | JavaScript |
|---|---|
| `transmission`, `deluge`, `kolibri`, `pat`, `kodi` | Its web interface. Deluge's own script is rebuilt here; its ExtJS library is not |
| `libkiwix` | The server's page skin |
| `yarn` | Its `cli-dist` bundle |
| `ghostwriter` | React and MathJax, for the preview |
| `arianna` | foliate-js, `pdf.js`, `zip.js`, `fflate.js`, `jszip.min.js` |
| `openboard` | Minified jQuery in its small web applications |
| `python3-yt-dlp-ejs` | yt-dlp's two YouTube solvers |

### Third-party code under `src/`

Two pieces of `src/` were not written for KDOS. Both are compiled here: Monocypher 4.0.3 in
`src/libs/libksig/monocypher/`, and `kdos-bb`, a [fork of the `bb`
demo](decisions.md#freezing-a-demo-rather-than-writing-one).

### What is removed

A prebuilt host object that fits no class is deleted or never installed. `go` drops its
race-detector runtime and BoringCrypto module, `john` its FPGA bitstreams, and `kolibri` its shared
objects. `hplip` fails its build if an HP object reaches the package. `xonotic-data` and
`sauerbraten` take only the data from archives that also hold engines.

### What a box runs

The catalogue is outside this rule, because nothing in it is part of the host. Its applications are
Debian trixie packages, or come from their publisher when Debian has none. None is in the base or
the binhost. See [Packs and boxes](../03-architecture/packs-and-boxes.md).

## See also

- [How KDOS differs](how-kdos-differs.md): KDOS beside other distributions
- [Principles](principles.md): the rules that follow from this chapter
- [Getting started](../02-user-guide/getting-started.md): downloading the ISO and booting it
- [Status](../06-reference/status.md): what is mature, and the size of the system in numbers

<!-- book-nav -->
---

*Part I — Introduction, chapter 1.* [Contents](../README.md) · Next: [2. How KDOS differs](how-kdos-differs.md)
