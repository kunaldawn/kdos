# Graphics drivers

This page is about the graphics stack of a KDOS machine: the layers of software between a program
that wants to draw and the [GPU]{.idx}, the graphics processor that does the drawing. Read it when
the desktop feels slow, when a video plays on the CPU, or when you want to know which driver your
machine uses.

The stack has three parts:

- **The kernel driver.** This is the part of the Linux kernel that talks to the GPU. A table on
  this page shows which kernel driver drives which GPU.
- **The [Mesa]{.idx} drivers above it.** Mesa is an open-source graphics library. Its drivers
  provide OpenGL and [Vulkan]{.idx} (programming interfaces a program uses to draw on a GPU),
  video decoding, and OpenCL (an interface for running calculations on a GPU).
- **The [firmware]{.idx}.** Firmware is code that a driver loads into the device it drives. Some
  GPUs need it before they start.

The page also shows how to tell what a machine is actually using, and how to choose the second GPU
of a laptop that has two. Everything here is the same on the live
[medium](../../kdos/06-reference/glossary.md#medium) and on an installed system.

Two related subjects are on other pages. KWin's own use of the GPU, and why Phosphor mode refuses
software rendering, is in [Phosphor mode](../../kdos/04-programs/kwin.md#phosphor-mode);
the video-decoding drivers per GPU are tabled in
[Media, colour and time](../../kdos/02-user-guide/administration.md#media-colour-and-time).

## Installation

The table lists the ports that make up the graphics stack and what each one provides. A
[port](../17-appendices/glossary.md#port) is one piece of software as KDOS packages it. DRM, the
Direct Rendering Manager, is the kernel's graphics subsystem. udev is the device manager: it acts
when the kernel reports a device.

| Port | Provides |
|:--|:--|
| [linux](#port-linux) | The kernel's DRM drivers, most of them as modules loaded when udev finds the device |
| [firmware-intel](#port-firmware-intel), [firmware-amd](#port-firmware-amd), [firmware-nvidia](#port-firmware-nvidia) | The firmware the Intel, AMD and NVIDIA kernel drivers load when they start. The installation medium carries Intel's and AMD's, and [firmware-nvidia-live](#port-firmware-nvidia-live), the part of NVIDIA's that covers the GeForce GTX 950 to the RTX 40; the whole of NVIDIA's is one `sudo kdos firmware sync` away. See [Microcode and firmware](microcode-and-firmware.md) |
| [libdrm](#port-libdrm) | The user-space side of the kernel's DRM interface |
| [mesa](#port-mesa) | The OpenGL, OpenGL ES, EGL, GBM and Vulkan drivers, the software renderers and a [VA-API]{.idx} driver |
| [mesa-opencl](#port-mesa-opencl) | OpenCL (rusticl), not on the installation medium: `kdos update install mesa-opencl`, run with `sudo` |
| [libglvnd](#port-libglvnd) | `libGL`, `libEGL` and `libGLX`, which dispatch to Mesa |
| [vulkan-loader](#port-vulkan-loader) | `libvulkan.so.1`, which finds Mesa's Vulkan drivers |
| [libva](#port-libva), [intel-media-driver](#port-intel-media-driver), [intel-gmmlib](#port-intel-gmmlib), [libva-intel-driver](#port-libva-intel-driver) | VA-API, and the two Intel video drivers (`iHD` and `i965`) |
| [vpl-gpu-rt](#port-vpl-gpu-rt), [libvpl](#port-libvpl) | Intel's oneVPL runtime for Quick Sync on Tiger Lake and newer, and the oneVPL dispatcher |
| [ocl-icd](#port-ocl-icd) | The OpenCL loader that finds rusticl |
| [switcheroo-control](#port-switcheroo-control) | Which GPU is discrete, on a machine with two |
| [mesa-demos](#port-mesa-demos), [vulkan-tools](#port-vulkan-tools), [libva-utils](#port-libva-utils), [glmark2](#port-glmark2), [nvtop](#port-nvtop) | `eglinfo`, `vulkaninfo`, `vkcube`, `vainfo`, a GL benchmark (`glmark2-wayland`, `glmark2-es2-wayland` and their `-drm` and `-gbm` builds) and a GPU monitor |

All of these are in the [base](../17-appendices/glossary.md#base) the ISO carries except the two
Intel video drivers with intel-gmmlib, vpl-gpu-rt and libvpl, glmark2 and nvtop. You install those
yourself. The command needs `sudo` because it writes to the running system:

- `sudo kdos update install intel-media-driver` adds hardware video decoding on Intel. On an older
  GPU, install `libva-intel-driver` instead.
- `sudo kdos update install <port>` adds any of the others (see
  [Installing software](updating.md#installing-software)).

No port provides NVIDIA's proprietary driver: an NVIDIA GPU is driven by `nouveau`, the open-source
kernel driver for NVIDIA GPUs, with Mesa's `nouveau` OpenGL driver and NVK for Vulkan.

The only service is `44_switcheroo-control`. A service here is a script the system runs at boot to
start a daemon, a program that keeps running in the background. The [`switcheroo-control`]{.idx}
recipe, the port's build instructions, writes the script, and the script starts its daemon only
when there are two GPUs:

<!-- kfs:include ports/core/hardware/switcheroo-control/build.sh lines=26-55 pin=3a21371ea8f0 -->

## Configuration

### The kernel drivers

The kernel driver is the lowest layer of the stack. A module is a piece of the kernel that lives
in its own file and is loaded when it is needed. The kernel configuration,
`ports/core/boot/linux/kdos.config`, builds the drivers for the GPUs of AMD, Intel and NVIDIA as
modules, which udev loads when it finds the device:

<!-- kfs:include ports/core/boot/linux/kdos.config lines=3445-3447 pin=36aa6a93a26c -->

<!-- kfs:include ports/core/boot/linux/kdos.config lines=3459-3465 pin=695dbc122b85 -->

<!-- kfs:include ports/core/boot/linux/kdos.config lines=3471-3473 pin=cdfdf4ee3873 -->

<!-- kfs:include ports/core/boot/linux/kdos.config lines=3497-3501 pin=108c9a793332 -->

The next table shows, for each GPU, its kernel driver and the Mesa drivers for OpenGL and Vulkan:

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

Some GPUs can be driven by two kernel drivers. You choose between them on the kernel command line,
the list of settings the boot loader passes to the kernel when it starts. How to add a parameter
is in
[Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md#adding-a-parameter-to-every-boot-of-an-installed-machine).

- **AMD.** GCN, Graphics Core Next, is the name of an AMD GPU architecture. The first two GCN
  generations, Southern Islands and Sea Islands, can be driven by either AMD driver.
  `CONFIG_DRM_AMDGPU_SI` and `CONFIG_DRM_AMDGPU_CIK` build their support into
  `amdgpu`, and the kernel then gives them to `amdgpu` by default.
  `radeon.si_support=1 amdgpu.si_support=0` (and the same pair with `cik_support`) on the kernel
  command line hands them back to `radeon`, which has no Vulkan driver.
- **Intel.** `xe` also knows Tiger Lake to Arrow Lake and the Arc A-series, but the kernel leaves
  those to `i915`. `i915.force_probe=!<device id> xe.force_probe=<device id>` on the kernel
  command line hands one to `xe`.

`virtio_gpu`, `simpledrm` and `bochs` are built into the kernel. The boot script `02_modules` also
loads the virtual machines' display drivers by name at boot, rather than leaving them to udev's
modalias match (the way udev picks a module from a device's identifier). It reads the names from
`fs/etc/modules-load.d/kdos-drm.conf`:

<!-- kfs:include fs/etc/modules-load.d/kdos-drm.conf -->

Two things about that list can mislead you when you read the logs:

- A built-in driver's line loads nothing. `02_modules` still logs it as `loaded:` in
  `/run/kdos-init.modules.log`, because `modprobe` succeeds.
- A module on hardware without its device loads, shows in `lsmod`, and binds nothing.

### Mesa

Gallium is Mesa's driver framework: its OpenGL drivers are Gallium drivers. The build names every
Gallium and Vulkan driver it compiles; each flag is explained on its [package page](#port-mesa):

<!-- kfs:include ports/core/gpu/mesa/build.sh lines=37-67 pin=976cb8a1a53a -->

Mesa can apply driver options to one application at a time (the `xmlconfig` build option). The
options come from Mesa's own files under `/usr/share/drirc.d/`, then from [`/etc/drirc`]{.idx} and
`~/.drirc` when they exist. KDOS ships neither of the last two.

### Video decoding

VA-API is the interface a program uses to ask the GPU to decode or encode video, and libva is the
library that provides it. libva is built for Wayland and DRM, with no X11:

<!-- kfs:include ports/core/gpu/libva/build.sh lines=12-20 pin=1ef4c6c5ee2f -->

Which video driver libva loads depends on the kernel driver:

- for `i915` it tries `iHD` and then `i965`;
- for `xe` it tries only `iHD`;
- for the Gallium GPUs it loads Mesa's.

Intel's Quick Sync has a second route through oneVPL: [vpl-gpu-rt](#port-vpl-gpu-rt) is the
runtime, `libmfx-gen.so.1.2`, which reaches the GPU through libva and `iHD`, so it needs
intel-media-driver beside it. GStreamer's `qsv` elements load it; `gst-inspect-1.0 qsv` lists the
encoders and decoders this machine's GPU offers, and lists none when the runtime or `iHD` is
missing.

### OpenCL

OpenCL lets a program run calculations on the GPU. Mesa's rusticl, the
[mesa-opencl](#port-mesa-opencl) port, is the one OpenCL driver. The installation medium does not
carry it, because it brings clang; `sudo kdos update install mesa-opencl` adds it.

rusticl offers a GPU only when told which drivers to expose. Every login shell, the kind that reads
`/etc/profile`, gets this from `fs/etc/profile.d/50-opencl.sh`:

<!-- kfs:include fs/etc/profile.d/50-opencl.sh lines=16-16 pin=6fbcb30bc062 -->

A value you set yourself, empty included, is kept.

## Usage

### Finding which driver a GPU uses

Start here when something graphical misbehaves. These three steps show which kernel driver took
each GPU and what it reported.

1. List the GPUs and their kernel drivers. `lspci -k` lists the machine's PCI devices with the
   kernel driver of each, and `grep` keeps the graphics devices:

   ```bash
   lspci -k | grep -A3 -E 'VGA|3D|Display'
   ```

   The `Kernel driver in use:` line names it. No such line means no driver took the device. A
   QEMU virtio GPU shows `virtio-pci` there: that is the PCI transport, and the DRM driver,
   `virtio_gpu`, sits on the virtio bus beneath it.
2. List the DRM devices the kernel made: `ls /sys/class/drm`. Each `cardN` is a GPU, and each
   `cardN-<connector>` (`card0-Virtual-1`, `card0-eDP-1`) one of its outputs; `renderD*` nodes are
   their render-only twins. In `/dev/dri`, `cardN` is mode 0660 for the `video` group and
   `renderD*` is open to everyone.
3. Read what the driver said as it started: `dmesg | grep -i -E 'drm|i915|xe|amdgpu|nouveau'`.
   `dmesg` prints the kernel's message log, and `grep` keeps the lines about graphics.

### Checking that the desktop is accelerated

A desktop is accelerated when the GPU draws it. Without a working hardware driver, Mesa draws on
the CPU instead, which is called software rendering. Each step below asks one layer of the stack
which driver it uses.

1. Ask KWin, the program that draws the desktop, which renderer it uses:

   ```bash
   qdbus6 org.kde.KWin /KWin supportInformation | grep -i -A3 'OpenGL'
   ```

   An `OpenGL renderer string` naming the GPU means KWin composites on it; `llvmpipe` means Mesa's
   software rasteriser, because no hardware driver took the GPU. System Settings → **About this
   System** shows the same as **Graphics Processor**.
2. Ask EGL which driver answers: `eglinfo -B`.
3. Ask Vulkan: `vulkaninfo --summary`. A list holding only `llvmpipe` means no hardware Vulkan
   driver loaded. `vkcube` draws a spinning cube in a window.
4. Ask VA-API: `vainfo`. It names the driver it loaded and the profiles it decodes and encodes.

### Running a program on the other GPU

An integrated GPU is part of the processor, and a discrete GPU is a separate chip or card. On a
laptop with an integrated and a discrete GPU, programs run on the one that drives the screen.
There are three ways to start a program on the other. Two of them set an environment variable:
`NAME=value` written before a command sets the variable for that one run.

1. `DRI_PRIME=1 <program>` selects the first other GPU, for OpenGL and Vulkan alike.
   `DRI_PRIME=1 vkcube` shows which one answers.
2. Where `switcheroo-control` is running (`service status switcheroo-control`), `switcherooctl
   list` names each GPU, and `switcherooctl launch <program>` starts a program on the discrete one
   with the environment that GPU needs.
3. For Vulkan alone, `MESA_VK_DEVICE_SELECT=list vulkaninfo` prints the devices and their
   `vendor:device` ids, and `MESA_VK_DEVICE_SELECT=<vendor>:<device> <program>` puts one first.

### Choosing a video driver by hand

You can pick the VA-API driver yourself. `LIBVA_DRIVER_NAME=i965 vainfo` loads the older
Intel driver instead of `iHD`, and `LIBVA_DRIVER_NAME=iHD` the newer one. The variable works for
any VA-API program, [`mpv`]{.idx} and [`ffmpeg`]{.idx} among them.

### Rendering in software

`LIBGL_ALWAYS_SOFTWARE=true <program>` runs an OpenGL program on `llvmpipe`, Mesa's software
renderer. Use it to tell a driver fault from a fault in the program.

### Watching the GPU

Three tools show what the GPU is doing while programs run:

- System Monitor shows the GPU's utilisation, memory, clock, temperature and power where the driver
  publishes them; see [System Monitor](../../kdos/04-programs/plasma-shell.md#system-monitor).
- `nvtop` shows the same per process, in a terminal.
- `GALLIUM_HUD=fps <program>` draws Mesa's own overlay over a GL client on a Gallium driver;
  `GALLIUM_HUD=help <program>` lists what it can show. See
  [The overlay, which is already on every machine](../../kdos/05-developer/testing.md#the-overlay-which-is-already-on-every-machine).

## Tips

- In a virtual machine with plain graphics KWin runs on software rendering and Phosphor mode is
  unavailable. That is expected. For hardware rendering, give the machine a virgl display, a
  virtual GPU that passes the guest's OpenGL calls to the host's GPU: QEMU's
  `-device virtio-vga-gl` together with a display that has OpenGL, such as `-display gtk,gl=on` or
  `-display egl-headless`. The full QEMU setup is in
  [Running KDOS as a guest](virtual-machines.md#running-kdos-as-a-guest).
- The checks above behave differently on plain graphics:
    - `eglinfo -B` and `vulkaninfo` crash with a segmentation fault in the desktop session.
    - `vainfo` loads `virtio_gpu_drv_video.so` and stops at
      `vaInitialize failed with error code 2`.
    - `nvtop` says `No GPU to monitor.`.
    - `LIBGL_ALWAYS_SOFTWARE=true eglinfo -B` and
      `VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json vulkaninfo --summary` answer
      for the software renderers, `llvmpipe` and lavapipe.
- With no VA-API driver for a GPU, `mpv` and `ffmpeg` decode in software without saying so.
  `vainfo` is the check.
- An empty `RUSTICL_ENABLE` hides every OpenCL device; `RUSTICL_ENABLE=llvmpipe` offers the CPU.
- `kdos why /usr/lib/<file>` names the package that owns a driver file; see
  [kdos why](../../kdos/04-programs/kdos-command.md#kdos-why-and-kdos-explain).

## Troubleshooting

**The desktop is slow, and KWin's renderer is `llvmpipe`.** KWin found no hardware renderer.

1. Run the steps in [Finding which driver a GPU uses](#finding-which-driver-a-gpu-uses). A GPU
   with no `Kernel driver in use:` line was not claimed.
2. Look for a firmware request in `dmesg | grep -i firmware`. A driver that cannot load firmware
   it requires does not start, and the screen stays on the firmware's framebuffer. That is the
   plain display the machine's own start-up firmware (UEFI or BIOS) set up, not firmware for the
   GPU.
3. Run `kdos doctor`. With `nouveau` bound and neither [`/lib/firmware/nvidia`]{.idx} nor
   `/lib/firmware/updates/nvidia`, it warns that the GPU cannot initialise.
4. Run `kdos firmware sync --dry-run`. It names the firmware port each GPU's driver needs and
   this machine has not got, as `firmware-nvidia module nouveau, pci 0000:01:00.0`;
   `sudo kdos firmware sync` installs it.

**`kdos doctor` warns that nouveau is bound and NVIDIA's firmware is absent.** `nouveau`
needs two kinds of NVIDIA firmware:

- NVIDIA's signed firmware, to accelerate a GPU from second-generation Maxwell (the GeForce
  GTX 950) on;
- its GSP firmware, to initialise a Turing or later GPU at all.

Both are the `firmware-nvidia` package. The installation medium carries the part of it that covers
the GTX 950 to the RTX 40, as `firmware-nvidia-live`, in `/lib/firmware/updates/nvidia`, a
directory the kernel looks in as well. An RTX 50 needs the whole package. Install it
with `sudo kdos firmware sync`, which finds it from the GPU, or
`sudo kdos update install firmware-nvidia`, then restart.

**`vainfo` fails or a video plays on the CPU.**

1. Run `vainfo` and read which driver it tried to open.
2. On Intel, try the other driver: `LIBVA_DRIVER_NAME=i965 vainfo`. Sandy Bridge, Ivy Bridge and
   Haswell are `i965`'s; Broadwell and newer are `iHD`'s.

**`vulkaninfo` lists only `llvmpipe`.** No hardware Vulkan driver loaded for this GPU. Check the
table under [The kernel drivers](#the-kernel-drivers): Intel GPUs before Ivy Bridge, and AMD GPUs
before GCN or handed to `radeon`, have no Mesa Vulkan driver.

**OpenCL finds no device.** Run `echo "$RUSTICL_ENABLE"`, which prints the variable's value. A
shell that did not source `/etc/profile` has it unset, and rusticl then offers nothing.

**`switcherooctl` finds no daemon.** `44_switcheroo-control` skips itself with fewer than two GPUs.
`service status switcheroo-control` says whether it runs (`[DOWN] switcheroo-control` when it does
not). Read its boot output in `/run/kdos-init.switcheroo-control.log`, which on a machine with one
GPU is `[SKIP] switcheroo-control: fewer than two GPUs`.

## Known gaps

- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal)
- [`btop`'s GPU panel is empty on Intel graphics unless btop runs as root](../../kdos/06-reference/known-gaps.md#btops-gpu-panel-is-empty-on-intel-graphics-unless-btop-runs-as-root)
- [Intel Quick Sync reaches GStreamer alone](../../kdos/06-reference/known-gaps.md#intel-quick-sync-reaches-gstreamer-alone)
- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)
- [Features whose library has no port](../../kdos/06-reference/known-gaps.md#features-whose-library-has-no-port):
  VDPAU, CUDA and NVENC among them

## See also

- [Phosphor mode](../../kdos/04-programs/kwin.md#phosphor-mode) and
  [Debugging](../../kdos/04-programs/kwin.md#debugging): KWin's renderer and its log
- [Media, colour and time](../../kdos/02-user-guide/administration.md#media-colour-and-time):
  hardware video decoding and OpenCL
- [Firmware](../../kdos/02-user-guide/administration.md#firmware)
- [System Monitor](../../kdos/04-programs/plasma-shell.md#system-monitor): the sensors System
  Monitor reads
- [kdos doctor](../../kdos/04-programs/kdos-command.md#kdos-doctor)
- [Microcode and firmware](microcode-and-firmware.md): the firmware a GPU driver loads
- [Displays and scaling](displays-and-scaling.md): outputs, modes and scale
- [Modules and sysctl](modules-and-sysctl.md): loading, blacklisting and passing options to a module

<!-- book-nav -->
---

*Part XVI. System administration, chapter 430.* Previous: [429. Displays and scaling](displays-and-scaling.md) · [Contents](../README.md) · Next: [431. Power management](power-management.md)
