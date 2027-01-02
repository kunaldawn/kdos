# Graphics drivers

A [GPU]{.idx} needs a kernel driver, a [Mesa]{.idx} driver above it for OpenGL and [Vulkan]{.idx}, and
often [firmware]{.idx}. Read this page when the desktop is slow, when a video plays on the processor, or
to choose the second GPU of a laptop.

## Installation

| Port | Provides |
|:--|:--|
| [linux](#port-linux) | The kernel drivers |
| [firmware-intel](#port-firmware-intel), [firmware-amd](#port-firmware-amd), [firmware-nvidia-live](#port-firmware-nvidia-live) | Firmware for Intel, AMD, and NVIDIA from the GTX 950 to the RTX 40 |
| [mesa](#port-mesa), [libglvnd](#port-libglvnd), [vulkan-loader](#port-vulkan-loader) | OpenGL, EGL, Vulkan, a [VA-API]{.idx} video driver and the software renderers |
| [switcheroo-control](#port-switcheroo-control) | Which GPU is the discrete one, on a machine with two |
| [mesa-demos](#port-mesa-demos), [vulkan-tools](#port-vulkan-tools), [libva-utils](#port-libva-utils) | `eglinfo`, `vulkaninfo`, `vkcube` and `vainfo` |

These are on the image. Install the rest when you need it, with `sudo kdos update install <port>`:

| Port | For |
|:--|:--|
| [intel-media-driver](#port-intel-media-driver) | Video decoding on Intel, Broadwell and newer |
| [libva-intel-driver](#port-libva-intel-driver) | Video decoding on Intel, Sandy Bridge to Haswell |
| [vpl-gpu-rt](#port-vpl-gpu-rt) | Intel Quick Sync, Tiger Lake and newer, with intel-media-driver |
| [mesa-opencl](#port-mesa-opencl) | OpenCL |
| [firmware-nvidia](#port-firmware-nvidia) | NVIDIA's RTX 50 |
| [glmark2](#port-glmark2), [nvtop](#port-nvtop) | A benchmark, and a GPU monitor |

NVIDIA's own driver is not a port. An NVIDIA card runs on `nouveau`, with Mesa's NVK for Vulkan.

## Configuration

### The kernel drivers

udev loads the driver when it finds the card. This is which one, and what sits above it:

| GPU | Kernel driver | Mesa OpenGL | Mesa Vulkan |
|:--|:--|:--|:--|
| Intel GMA 900 to 3150 | `i915` | `i915` | none |
| Intel GMA X3000 to Haswell | `i915` | `crocus` | `intel_hasvk`, from Ivy Bridge |
| Intel Broadwell | `i915` | `iris` | `intel_hasvk` |
| Intel Skylake to Arrow Lake, Arc A-series | `i915` | `iris` | `intel` (ANV) |
| Intel Lunar Lake, Arc B-series, Panther Lake | `xe` | `iris` | `intel` (ANV) |
| AMD, before GCN | `radeon` | `r300`, `r600` | none |
| AMD, GCN and newer | `amdgpu` | `radeonsi` | `amd` (RADV) |
| NVIDIA | `nouveau` | `nouveau` | `nouveau` (NVK) |
| QEMU virtio, VMware | `virtio_gpu`, `vmwgfx` | `virgl`, `svga` | `virtio` (Venus) |
| None of the above | `simpledrm` on the firmware's framebuffer | `llvmpipe`, `softpipe` | `swrast` (lavapipe) |

Two families can run on either of two drivers. Choose the other one on the
[kernel command line](boot-menu-and-kernel-parameters.md#adding-a-parameter-to-every-boot-of-an-installed-machine):

- **AMD Southern and Sea Islands**, the first two GCN generations, back to `radeon`, which has no
  Vulkan: `radeon.si_support=1 amdgpu.si_support=0`, or the same pair with `cik_support`.
- **Intel Tiger Lake to Arrow Lake and Arc A**, to `xe`:
  `i915.force_probe=!<device id> xe.force_probe=<device id>`.

The displays of virtual machines are also loaded by name at boot, from
`/etc/modules-load.d/kdos-drm.conf`. So `lsmod` can show a driver for a card the machine does not have.

### Options for one program

Mesa reads [`/etc/drirc`]{.idx} and `~/.drirc` when they exist. KDOS ships neither.

### Video decoding

With `i915`, the video library tries Intel's newer driver, `iHD`, then the older `i965`. With `xe` it
tries only `iHD`. For other cards it loads Mesa's. `gst-inspect-1.0 qsv` lists what Quick Sync offers.

### OpenCL

[mesa-opencl](#port-mesa-opencl) is the one OpenCL driver. It offers only the GPUs that `RUSTICL_ENABLE`
names, and every login shell sets that:

<!-- kfs:include fs/etc/profile.d/50-opencl.sh lines=16-16 pin=6fbcb30bc062 -->

A value of your own is kept. An empty one hides every device, and `llvmpipe` offers the processor.

## Usage

### Finding which driver a GPU uses

```bash
lspci -k | grep -A3 -E 'VGA|3D|Display'
sudo dmesg | grep -i -E 'drm|i915|xe|amdgpu|nouveau'
```

Without a `Kernel driver in use:` line, no driver took the card. A QEMU virtio card shows `virtio-pci`
there. The second shows what the driver said as it started. `ls /sys/class/drm` lists the cards and
their outputs.

### Checking that the desktop is accelerated

```bash
qdbus6 org.kde.KWin /KWin supportInformation | grep -i -A3 'OpenGL'
eglinfo -B
vulkaninfo --summary
vainfo
```

The first asks KWin, and the others ask OpenGL, Vulkan and the video driver. A renderer that names your
card is right. `llvmpipe` means that the processor draws.

### Running a program on the other GPU

```bash
DRI_PRIME=1 <program>                # OpenGL and Vulkan
switcherooctl list                   # the GPUs
switcherooctl launch <program>       # on the discrete one
```

For Vulkan alone, `MESA_VK_DEVICE_SELECT=list vulkaninfo` prints the devices, and
`MESA_VK_DEVICE_SELECT=<vendor>:<device> <program>` puts one first.

### Choosing a driver by hand

- `LIBVA_DRIVER_NAME=i965 <program>` picks Intel's older video driver, and `iHD` the newer one.
- `LIBGL_ALWAYS_SOFTWARE=true <program>` draws OpenGL on the processor. If a fault goes away, it is the
  driver's.

### Watching the GPU

System Monitor shows its load, memory, clock and temperature, `nvtop` shows them for each process, and
`GALLIUM_HUD=fps <program>` draws an overlay on an OpenGL program.

## Tips

- A virtual machine with a plain display runs on software rendering. Give it a
  [virgl display](virtual-machines.md#running-kdos-as-a-guest) for hardware rendering. On a plain
  display, `eglinfo` and `vulkaninfo` crash in the desktop session, and `vainfo` fails.
- `mpv` and `ffmpeg` fall back to the processor without saying so. `vainfo` is the check.
- `kdos why /usr/lib/<file>` names the package that owns a driver file.

## Troubleshooting

**The desktop is slow, and KWin's renderer is `llvmpipe`.** See what the machine lacks, and install it:

```bash
sudo kdos firmware sync --dry-run
sudo kdos firmware sync
```

Then restart. If nothing is missing, look for a failed load in `sudo dmesg | grep -i firmware`.

**`kdos doctor` warns that NVIDIA's firmware is absent.** `nouveau` needs it for speed from the GTX 950
on, and cannot start a Turing or newer card without it. An RTX 50 needs the whole package, which
`sudo kdos firmware sync` installs.

**`vainfo` fails, or a video plays on the processor.** On Intel, install the driver for your generation
from the table above, or try the other with `LIBVA_DRIVER_NAME`.

**`vulkaninfo` lists only `llvmpipe`.** No Vulkan driver loaded. The [table](#the-kernel-drivers) shows
the cards that have none.

**OpenCL finds no device.** Install `mesa-opencl`. Then check `echo "$RUSTICL_ENABLE"`: a shell that did
not read `/etc/profile` has it unset.

**`switcherooctl` finds no daemon.** The service starts only on a machine with two GPUs. Its log is
`/run/kdos-init.switcheroo-control.log`.

## Known gaps

- [The installation medium leaves RTX 50 and the less common firmware out](../../kdos/06-reference/known-gaps.md#the-installation-medium-leaves-rtx-50-and-the-less-common-firmware-out)
- [Intel Quick Sync reaches GStreamer alone](../../kdos/06-reference/known-gaps.md#intel-quick-sync-reaches-gstreamer-alone)
- [`btop`'s GPU panel is empty on Intel graphics unless btop runs as root](../../kdos/06-reference/known-gaps.md#btops-gpu-panel-is-empty-on-intel-graphics-unless-btop-runs-as-root)

## See also

- [Phosphor mode](../../kdos/04-programs/kwin.md#phosphor-mode) and
  [debugging KWin](../../kdos/04-programs/kwin.md#debugging)
- [Microcode and firmware](microcode-and-firmware.md), [Displays and scaling](displays-and-scaling.md),
  [Modules and sysctl](modules-and-sysctl.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 432.* Previous: [431. Displays and scaling](displays-and-scaling.md) · [Contents](../README.md) · Next: [433. Power management](power-management.md)
